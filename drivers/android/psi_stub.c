// SPDX-License-Identifier: GPL-2.0
/*
 * No-op PSI driver for Simple LMK
 *
 * SIMPLE_LMK depends on !PSI, but newer Android releases rely on the
 * /proc/pressure files being present. Expose no-op pressure files so
 * userspace can find them without enabling PSI and fighting Simple LMK.
 */

#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/poll.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/types.h>
#include <linux/wait.h>

static bool psi_enable = true;

static int __init setup_psi(char *str)
{
	return kstrtobool(str, &psi_enable) == 0;
}
__setup("psi=", setup_psi);

static int psi_show(struct seq_file *m, bool full)
{
	seq_puts(m, "some avg10=0.00 avg60=0.00 avg300=0.00 total=0\n");
	if (full)
		seq_puts(m, "full avg10=0.00 avg60=0.00 avg300=0.00 total=0\n");

	return 0;
}

static int psi_io_show(struct seq_file *m, void *v)
{
	return psi_show(m, true);
}

static int psi_memory_show(struct seq_file *m, void *v)
{
	return psi_show(m, true);
}

static int psi_cpu_show(struct seq_file *m, void *v)
{
	return psi_show(m, false);
}

static int psi_io_open(struct inode *inode, struct file *file)
{
	return single_open(file, psi_io_show, NULL);
}

static int psi_memory_open(struct inode *inode, struct file *file)
{
	return single_open(file, psi_memory_show, NULL);
}

static int psi_cpu_open(struct inode *inode, struct file *file)
{
	return single_open(file, psi_cpu_show, NULL);
}

static ssize_t psi_write(struct file *file, const char __user *user_buf,
			 size_t nbytes, loff_t *ppos)
{
	/* Accept any trigger request; pressure never rises in this stub */
	return nbytes;
}

static ssize_t psi_io_write(struct file *file, const char __user *user_buf,
			    size_t nbytes, loff_t *ppos)
{
	return psi_write(file, user_buf, nbytes, ppos);
}

static ssize_t psi_memory_write(struct file *file, const char __user *user_buf,
				size_t nbytes, loff_t *ppos)
{
	return psi_write(file, user_buf, nbytes, ppos);
}

static ssize_t psi_cpu_write(struct file *file, const char __user *user_buf,
			     size_t nbytes, loff_t *ppos)
{
	return psi_write(file, user_buf, nbytes, ppos);
}

static DECLARE_WAIT_QUEUE_HEAD(psi_waitq);

static __poll_t psi_fop_poll(struct file *file, poll_table *wait)
{
	poll_wait(file, &psi_waitq, wait);
	return DEFAULT_POLLMASK;
}

static int psi_fop_release(struct inode *inode, struct file *file)
{
	return single_release(inode, file);
}

static const struct file_operations psi_io_fops = {
	.open           = psi_io_open,
	.read           = seq_read,
	.llseek         = seq_lseek,
	.write          = psi_io_write,
	.poll           = psi_fop_poll,
	.release        = psi_fop_release,
};

static const struct file_operations psi_memory_fops = {
	.open           = psi_memory_open,
	.read           = seq_read,
	.llseek         = seq_lseek,
	.write          = psi_memory_write,
	.poll           = psi_fop_poll,
	.release        = psi_fop_release,
};

static const struct file_operations psi_cpu_fops = {
	.open           = psi_cpu_open,
	.read           = seq_read,
	.llseek         = seq_lseek,
	.write          = psi_cpu_write,
	.poll           = psi_fop_poll,
	.release        = psi_fop_release,
};

static int __init psi_proc_init(void)
{
	proc_mkdir("pressure", NULL);
	proc_create("pressure/io", 0, NULL, &psi_io_fops);
	proc_create("pressure/memory", 0, NULL, &psi_memory_fops);
	proc_create("pressure/cpu", 0, NULL, &psi_cpu_fops);

	return 0;
}
module_init(psi_proc_init);
