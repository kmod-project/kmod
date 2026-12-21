#include <linux/init.h>
#include <linux/module.h>
#include <linux/printk.h>

#include "mod-loop.h"

static int __init test_module_init(void)
{
	printL();
	printM();

	return 0;
}
module_init(test_module_init);

void printM(void)
{
	pr_warn("Hello, world M\n");
}
EXPORT_SYMBOL(printM);

MODULE_AUTHOR("GuguguYun <2221546560@qq.com>");
MODULE_LICENSE("LGPL");
MODULE_DESCRIPTION("dummy test module");
