/*
 * Copyright (C) 2019 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/cred.h>
#include <linux/crypto.h>
#include <linux/errno.h>
#include <linux/file.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/types.h>
#include <linux/uio.h>
#include <linux/version.h>
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 15, 0)
#include <crypto/sha2.h>
#else
#include <crypto/sha.h>
#endif

#include "tzdev_internal.h"
#include "core/cred.h"
#include "core/log.h"
#include "core/subsystem.h"
#include "core/sysdep.h"
#include "debug/trace.h"

static const uint8_t kernel_client_hash[CRED_HASH_SIZE] = {
	0x49, 0x43, 0x54, 0xd8, 0x88, 0x45, 0x37, 0xaa,
	0x95, 0xff, 0x73, 0x57, 0x22, 0x07, 0xc9, 0x01,
	0x60, 0x09, 0x57, 0x37, 0xe5, 0x42, 0x6c, 0x5f,
	0xfa, 0x94, 0x79, 0x6b, 0xc9, 0x37, 0x39, 0x7e
};

/*
 * TEEgris 4.2.0 Secure OS (A226B) expects SHA-256 of the executable ELF file,
 * matching Kernel_a22x/drivers/misc/tzdev/4.2.0/core/cred.c.
 */
static int tz_crypto_file_sha256(uint8_t hash[SHA256_DIGEST_SIZE], struct file *file)
{
	loff_t i_size, offset = 0;
	struct crypto_shash *tfm;
	char *rbuf;
	int ret = 0;

	rbuf = kzalloc(PAGE_SIZE, GFP_KERNEL);
	if (!rbuf)
		return -ENOMEM;

	i_size = i_size_read(file_inode(file));

	tfm = crypto_alloc_shash("sha256", 0, 0);
	if (IS_ERR(tfm)) {
		ret = PTR_ERR(tfm);
		goto out_free_rbuf;
	}

	{
		SHASH_DESC_ON_STACK(desc, tfm);
		sysdep_shash_desc_init(desc, tfm);

		ret = crypto_shash_init(desc);
		if (ret < 0)
			goto out_free_tfm;

		while (offset < i_size) {
			struct kvec iov = { .iov_base = rbuf, .iov_len = PAGE_SIZE };
			struct iov_iter iter;
			ssize_t rbuf_len;

			iov_iter_kvec(&iter, ITER_DEST, &iov, 1, PAGE_SIZE);
			rbuf_len = vfs_iter_read(file, &iter, &offset, 0);
			if (rbuf_len <= 0) {
				if (rbuf_len < 0)
					ret = rbuf_len;
				break;
			}

			ret = crypto_shash_update(desc, rbuf, rbuf_len);
			if (ret)
				break;
		}

		if (!ret)
			crypto_shash_final(desc, hash);

		shash_desc_zero(desc);
	}

out_free_tfm:
	crypto_free_shash(tfm);
out_free_rbuf:
	kfree(rbuf);

	return ret;
}

static int tz_format_cred_user(struct tz_cred *cred)
{
	uint8_t hash[SHA256_DIGEST_SIZE];
	struct file *exe_file;
	struct task_struct *task = current;
	int ret = 0;

	exe_file = sysdep_get_exe_file(task);
	if (!exe_file) {
		log_error(tzdev_cred, "mm has no associated executable file\n");
		return -ENOENT;
	}

	ret = tz_crypto_file_sha256(hash, exe_file);
	fput(exe_file);
	if (ret) {
		log_error(tzdev_cred, "Failed to calculate file hash, ret=%d\n", ret);
		return ret;
	}

	memcpy(&cred->hash, hash, SHA256_DIGEST_SIZE);
	cred->type = TZ_CRED_HASH;

	cred->pid = task->tgid;
	cred->uid = __kuid_val(current_uid());
	cred->gid = __kgid_val(current_gid());

	return 0;
}

static int tz_format_cred_kernel(struct tz_cred *cred)
{
	cred->type = TZ_CRED_KERNEL;
	cred->pid = current->real_parent->pid;
	cred->uid = __kuid_val(current_uid());
	cred->gid = __kgid_val(current_gid());

	memcpy(&cred->hash, &kernel_client_hash, SHA256_DIGEST_SIZE);

	return 0;
}

int tz_format_cred(struct tz_cred *cred, int is_kern)
{
	BUILD_BUG_ON(sizeof(pid_t) != sizeof(cred->pid));
	BUILD_BUG_ON(sizeof(uid_t) != sizeof(cred->uid));
	BUILD_BUG_ON(sizeof(gid_t) != sizeof(cred->gid));

	return (current->mm && !is_kern) ? tz_format_cred_user(cred) : tz_format_cred_kernel(cred);
}
