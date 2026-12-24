MODINFO(8) "kmod" "modinfo"

# NAME

modinfo - Show information about a Linux Kernel module

# SYNOPSIS

*modinfo* [*-0*] [*-F* _field_] [*-k* _kernel_] _modulename_|_filename_

*modinfo* *-J* [*-k* _kernel_] _modulename_|_filename_...

*modinfo* *-V*

*modinfo* *-h*

# DESCRIPTION

*modinfo* extracts information from the Linux Kernel modules given on the
command line. If the module name is not a filename, then the @MODULE_DIRECTORY@/
_version_ directory is searched, as is also done by *modprobe*(8) when loading
kernel modules.

*modinfo* by default lists each attribute of the module in form _fieldname_ :
_value_, for easy reading. The filename is listed the same way (although it's
not really an attribute).

This version of *modinfo* can understand modules of any Linux Kernel
architecture.

# OPTIONS

*-V*, *--version*
	Print the *modinfo* version.

*-F* _field_, *--field* _field_
	Only print this _field_ value, one per line. This is most useful for
	scripts. Field names are case-insensitive. Common fields (which may not
	be in every module) include author, description, license, parm, depends,
	and alias. There are often multiple parm, alias and depends fields. The
	special _field_ filename lists the filename of the module.

*-b* _basedir_, *--basedir* _basedir_
	Root directory for modules, / by default.

*-k* _kernel_
	Provide information about a kernel other than the running one. This is
	particularly useful for distributions needing to extract information
	from a newly installed (but not yet running) set of kernel modules. For
	example, you wish to find which firmware files are needed by various
	modules in a new kernel for which you must make an initrd/initramfs
	image prior to booting.

*-0*, *--null*
	Use the ASCII zero character to separate _field_ values, instead of a new
	line. This is useful for scripts, since a new line can theoretically
	appear inside a _field_.

*-J*, *--json*
	Print the information as a single JSON document: an array with one object
	per module, in the order given on the command line. Modules which could
	not be processed are omitted.

	The object keys are the _field_ names, with filename always present. The
	value is a string or, when a _field_ is present multiple times, an array
	of strings. The parm _field_ is always an array of objects, one per module
	parameter, each with a name and optional description and type strings.

	Bytes which are not valid UTF-8 are replaced with U+FFFD.

	This option cannot be combined with *--field*, its shortcuts listed below
	or *--null*.

*-a* *--author*, *-d* *--description*, *-l* *--license*, *-p* *--parameters*, *-n* *--filename*
	These are shortcuts for the *--field* flag's author, description,
	license, parm and filename arguments, to ease the transition from the
	old modutils *modinfo*.

*-h*, *--help*
	Print the help message and exit.

# SEE ALSO

*modprobe*(8)
