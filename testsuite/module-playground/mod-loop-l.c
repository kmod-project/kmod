#include <linux/init.h>
#include <linux/module.h>
#include <linux/printk.h>

#include "mod-loop.h"

static int __init test_module_init(void)
{
	printL();
	printM();
	printN();

	return 0;
}
module_init(test_module_init);

void printL(void)
{
	pr_warn("Hello, world L\n");
}
EXPORT_SYMBOL(printL);

MODULE_AUTHOR("GuguguYun <2221546560@qq.com>");
MODULE_LICENSE("LGPL");
MODULE_DESCRIPTION("dummy test module");
