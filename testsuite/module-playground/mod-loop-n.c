#include <linux/init.h>
#include <linux/module.h>
#include <linux/printk.h>

#include "mod-loop.h"

static int __init test_module_init(void)
{
	printN();
	printO();

	return 0;
}
module_init(test_module_init);

void printN(void)
{
	pr_warn("Hello, world N\n");
}
EXPORT_SYMBOL(printN);

MODULE_AUTHOR("GuguguYun <2221546560@qq.com>");
MODULE_LICENSE("LGPL");
MODULE_DESCRIPTION("dummy test module");
