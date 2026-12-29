Devices
=======

MSIM can be configured with any number of device instances.
Every device instance has a given type.
This section describes the available types of devices and their properties.

.. contents:: Overview
   :local:
   :depth: 1



MIPS Processor ``dr4kcpu``
--------------------------

The ``dr4kcpu`` device encapsulates a MIPS R4000 processor.

Initialization parameters: none
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Commands
^^^^^^^^

``help [cmd]``
   Display a help text for the specified command or a list of available commands.
``info``
   Display the processor configuration
``stat``
   Display processor statistics
``cp0d [rn]``
   Dump contents of CP0 register(s)
``tlbd``
   Dump the content of TLB
``md saddr size``
   Dump specified TLB mapped memory block
``id sa cnt``
   Dump instructions from specified TLB mapped memory
``rd``
   Dump contents of CPU general registers
``goto addr``
   Go to address
``break addr``
   Add code breakpoint
``bd``
   Dump configured code breakpoints
``br addr``
   Remove configured code breakpoint

Examples
^^^^^^^^

Example of the ``help`` command:

.. code:: msim

   [msim] add dr4kcpu mips1
   [msim] mips1 help
   Command & arguments  Description
   -------------------- -------------------->
   help [cmd]           Display this help text
   info                 Display configuration information
   stat                 Display processor statistics
   cp0d [rn]            Dump contents of the coprocessor 0 register(s)
   tlbd                 Dump content of TLB
   md saddr size        Dump specified TLB mapped memory block
   id saddr cnt         Dump instructions from specified TLB mapped memory
   rd                   Dump contents of CPU general registers
   goto addr            Go to address
   break addr           Add code breakpoint
   bd                   Dump code breakpoints
   br addr              Remove code breakpoint
   [msim]

Example of the ``info`` command:

.. code:: msim

   [msim] mips1 info
   type:R4000.32
   [msim]

Example of the ``stat`` command:

.. code:: msim

   [msim] mips1 stat
   cycles total:853037 in kernel:853037 in user:0 in stdby:0 tlb refill:0
                         invalid: 0 modified:0
                         interrupts 0:0 1:0 2:0 3:0 4:0 5:0 6:0 7:0
   [msim]

Example of the ``cp0d`` command:

.. code:: msim

   [msim] mips1 cp0d
     no name       hex dump  readable dump
     00 Index      0000002F  index: 2F res: 0 p: 0
     01 Random     00000003  random: 03, res: 0000000
     02 EntryLo0   00000006  g: 0 v: 1 d: 1 c: 0 pfn: 000000 res: 0
     03 EntryLo1   00000000  g: 0 v: 0 d: 0 c: 0 pfn: 000000 res: 0
     04 Context    00000000  res: 0 badvpn2: 00000 ptebase: 000
     05 PageMask   001FE000  res1: 0000 mask: 0FF (1M) res2: 00
     06 Wired      00000001  wired: 1 res: 0000000
     08 BadVAddr   00000000  badvaddr: 00000000
     09 Count      0005A993  count: 5a993
     0a EntryHi    00000000  asid: 00 res: 0 vpn2: 00000
     0b Compare    0005ACDC  compare: 5acdc
     0c Status     00008001  ie: 1 exl: 0 erl: 0 ksu: 0 ux: 0 sx: 0 kx: 0
                             im: 80 de: 0 ce: 0 ch: 0 res1: 0 sr: 0 ts: 0
                             bev: 0 res2: 0 re: 0 fr: 0 rp: 0 cu: 0
     0d Cause      00000000  res1: 0 exccode: 00 res2: 0 ip: 00 res3: 00
                             ce: 0 res4: 0 bd: 0
     0e EPC        80401344  epc: 80401344
     0f PRId       00000200  rev: 00 imp: 02 res: 0000
     10 Config     00000000  k0: 0 cu: 0 db: 0 b: 0 dc: 0 ic: 0 res: 0 eb: 0
                             em: 0 be: 0 sm: 0 sc: 0 ew: 0 sw: 0 ss: 0 sb: 0
                             ep: 0 ec: 0 cm: 0
     11 LLAddr     00000000  lladdr: 00000000
     12 WatchLo    00000000  w: 0 r: 0 res: 0 paddr0: 00000000
     13 WatchHi    00000000  res: 00000000 paddr1: 0
     14 XContext
     1e ErrorEPC   00000000  errorepc: 00000000
   [msim]

Example of the ``tlbd`` command:

.. code:: msim

   [msim] mips1 tlbd
    [             general             ][    subp 0    ][    subp 1    ]
     no    vpn      mask        g asid  v d   pfn    c  v d   pfn    c
     00  00000000 FFE00000:1M   0  00   1 1 00000000 0  0 0 00000000 0
     01  00000000 FFE00000:1M   0  ff   1 1 00000000 0  0 0 00000000 0
   [msim]

Example of the ``rd`` command:

.. code:: msim

   [msim] mips1 rd
   processor p0
      0 00000000   at 81000000   v0 62935B2A   v1 62312A00   a0 00000001
     a1 0000004A   a2 0000002E   a3 0000002D   t0 00000000   t1 00000000
     t2 00000000   t3 00000000   t4 00000000   t5 00000000   t6 00000000
     t7 00000000   s0 000D5427   s1 81000000   s2 805ACE55   s3 00000000
     s4 00000000   s5 00000000   s6 00000000   s7 00000000   t8 00000000
     t9 00000000   k0 00000000   k1 00000000   gp 00000000   sp 00013050
     fp 00000000   ra 80401308   pc 80401310   lo 40689065   hi 320BBCB7
   [msim]




32-bit RISC-V Processor ``drvcpu``
----------------------------------

The ``drvcpu`` device encapsulates a RISC-V RV32IMA processor.

Initialization parameters: none
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Commands
^^^^^^^^

``help [cmd]``
   Display a help text for the specified command or a list of available commands.
``info``
   Display the processor configuration
``rd``
   Dump contents of CPU general registers
``csrd [name|number|subcommand]``
   Dump the contents of the specified CSR or some CSRs.
      Dumps contents of predefined CSRs without a parameter.
      Specifying a CSR number or name dump the selected CSR.
      Selecting a subcommand prints one of the following subsets of CSRs:

      - ``mmode`` - dumps all M-mode CSRs
      - ``smode`` - dumps all S-mode CSRs
      - ``counters`` - dumps all counter and counter setup CSRs
      - ``all`` - dumps all CSRs
``tr <addr>``
   Translates the specified virtual address based on the current CPU state and describes the translation process.
      PTEs are dumped in the following format: ``PTE: [ PPN: <ppn> RSW: <rsw> DAGU XWRV]``,
      where ``DAGU`` and ``XWRV`` are either these letters when the corresponding bits are set (i.e. equal to 1),
      or ``-`` when the corresponding bits are clear (i.e. equal to 0).
      Execute ``tlbflush`` before this command when using the TLB for the translation is not desired (but note that flushing the TLB can change the behavior of the simulated program.)
``str <root phys> <addr>``
   Translates the specified virtual address using the pagetable specified by the physical address of its root and describes the translation process.
      Output format is the same as for ``tr``.
      The translation does not use the TLB and ignores the CPU state.
      Note that the root physical address has to be aligned to the size of a page (``4096``).
``ptd [verbose|v]``
   Prints out all valid PTEs in the pagetable currently pointed to by the satp CSR.
   Adding the ``verbose`` parameter (or simply ``v``) prints out all nonzero PTEs.
``sptd <root phys> [verbose|v]``
   Prints out all valid PTEs in the pagetable with its root pagetable located at ``phys`` (physical address).
   Note that this address has to be aligned to the size of a page (``4096``).
   Adding the ``verbose`` parameter (or simply ``v``) prints out all nonzero PTEs.
``tlbd``
   Dump the contents of the TLB, split by page size.
``tlbresize <size>``
   Resize the TLB by specifying its new size.
``tlbflush``
   Removes all entries from the TLB.
``asidlen <length>``
   Changes the bit-length of ASIDs.

Examples
^^^^^^^^

Example of the ``rd`` command:

.. code:: msim

   [msim] risc1 rd
   processor 0
     zero:        0    ra:        0    sp:        0    gp:        0
       tp:        0    t0:        0    t1:        0    t2:        0
    s0/fp:        0    s1:        0    a0:        0    a1:        0
       a2:        0    a3:        0    a4:        0    a5:        0
       a6:        0    a7:        0    s2:        0    s3:        0
       s4:        0    s5:        0    s6:        0    s7:        0
       s8:        0    s9:        0   s10:        0   s11:        0
       t3:        0    t4:        0    t5:        0    t6:        0
       pc: f0000000
   [msim]

Example of the ``csrd`` command:

.. code:: msim

   [msim] risc1 csrd sstatus
   sstatus (0x100):
   sstatus 0x00000000 [ SD 0, MXR 0, SUM 0, XS 00, FS 00, VS 00, SPP U, UBE 0, SPIE 0, SIE 0 ]
   [msim]


Example of the ``tlbd`` command:

.. code:: msim

   [msim] risc1 tlbd
   TLB    size: 48 entries    Entries shown in LRU order.
      index:       virt => phys        [ info ]
          0: 0x00400000 => 0x000000000 [ ASID: 0, GLOBAL: F, MEGAPAGE: T ]
          1: 0xf0000000 => 0x0f0000000 [ ASID: 1, GLOBAL: T, MEGAPAGE: F ]
          2: 0x00400000 => 0x000400000 [ ASID: 2, GLOBAL: F, MEGAPAGE: T ]
   [msim]


64-bit RISC-V Processor ``drv64cpu``
------------------------------------

The ``drv64cpu`` device encapsulates a RISC-V RV64IMA processor.

Initialization parameters: none
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Commands
^^^^^^^^

The command and behavior is virtually identical to ``drvcpu`` but the CPU is
emulating a 64-bit RISC-V processor.


Read/write memory ``rwm``
-------------------------

The ``rwm`` device represents a read/write random access memory region.
The memory block could be a general memory or mapped from a file.

Initialization parameters: ``address``
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

``address``
   Starting physical address of the memory block.

Commands
^^^^^^^^

``help [cmd]``
   Print a help on the command specified of a list of available commands.
``info``
   Print the device information (block address, size and type)
``stat``
   Print device statistics (none).
``generic size``
   Set the size of the memory block.
``fmap filename``
   Map the contents of the memory block from a file specified.
``fill [value]``
   Fill the memory block with zeros or the specified word value.
``load filename``
   Load the contents of the memory block from a file specified.
``save filename``
   Save the contents of the memory block to a file specified.

Examples
^^^^^^^^

Example of the ``info`` command.

.. code:: msim

   [msim] startmem info
   start:0x1fc00000 size:1k type:mem
   [msim]

In the following example, the ``add`` command creates a read/write memory
region ``mx`` starting at the physical address 0x00001000.
The size of the region is set to 256 KB via the ``generic`` command.

.. code:: msim

   [msim] add rwm mx 0x1000
   [msim] mx generic 256k
   [msim]

The content of the read-write memory can be changed as expected from the code
running in the simulator:

.. code:: c

    1 volatile char *p = (char * ) 0x1000;  /* assume 1:1 identity memory mapping */
    2 char c = *p;  /* c contains a byte value read from the address 0x00001000 */
    3 *p += 1;
    4 char d = *p;  /* d contains a byte value read from the address 0x00001001 */




Read-only memory ``rom``
------------------------

The ``rom`` device represents a read-only random access memory region.

Initialization parameters: ``address``
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

``address``
   Starting physical address of the memory block.

Commands
^^^^^^^^

``help [cmd]``
   Print a help on the command specified or a list of available commands.
``info``
   Print the device information (block address, size and type)
``stat``
   Print device statistics (none).
``generic size``
   Set the size of the memory block.
``fmap filename``
   Map the contents of the memory block from a file specified.
``fill [value]``
   Fill the memory block with zeros or the specified word value.
``load filename``
   Load the contents of the memory block from a file specified.
``save filename``
   Save the contents of the memory block to a file specified.


Examples
^^^^^^^^

In the following example, the ``add`` command creates a read-only memory
region ``mx`` starting at the physical address 0x00001000.
The size of the region is set to 256 KB via the ``generic`` command.

.. code:: msim

   [msim] add rom mx 0x1000
   [msim] mx generic 256k
   [msim]

All attempts to write into read-only memory are silently ignored.

.. code:: c

    1 volatile char *p = (char * ) 0x1000;  /* assume 1:1 identity memory mapping */
    2 char c = *p;  /* c contains a byte value read from the address 0x00001000 */
    3 *p = ~c;      /* write access is ignored */
    4 char d = *p;  /* c == d */




No-access memory ``dnomem``
---------------------------

The ``dnomem`` device represents a memory region where any reads or writes
terminates with simulation failure.

The device is meant as a debugging aid to ensure our code is not accessing
non-existent memory.

The device operates in three modes. In the default ``warn`` mode, attempts
to access are printed to console but the simulation continues.
In ``break`` mode, the simulation is switched to interactive mode after each
access.
And in ``halt`` mode, the simulation is immediately terminated.

It is possible to dump registers of the CPU that caused the violation
automatically by setting ``rd yes``.


Initialization parameters: ``address`` ``size``
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

``address``
   Starting physical address of the memory block.
``size``
   Memory size.

Commands
^^^^^^^^

``help [cmd]``
   Print a help on the command specified or a list of available commands.
``info``
   Print the device information (block address, size and mode)
``mode``
   Set device mode (either ``warn``, ``halt`` or ``break``).
``rd``
   Whether to dump registers on violation (``yes`` or ``no``).


Examples
^^^^^^^^

In the following example, the ``add`` command creates a protected memory
region ``nomem`` starting at the physical address 0x08000000.
The size of the region is set to 4 KB.

.. code:: msim

   [msim] add dnomem nomem 0x08000000 0x1000
   [msim]

All attempts to read/write into this memory are reported.

.. code:: asm

    la $a0, 0x88000004
    lw $a1, 0($a0)
    /* <msim> Alert: Ignoring READ (at 0x008000004, 0x4 inside nomem). */

If we configure the device to ``mode`` ``halt``, the simulation is halted upon
reaching the ``lw`` instruction. By using ``nomem rd yes``, registers are
dumped before the machine is halted.

.. code:: msim

   [msim] nomem rd yes
   [msim] nomem mode halt
   [msim]
   # la $a0, 0x88000004
   # lw $a1, 0($a0)
   # <msim> Alert: Halting after forbidden READ (at 0x008000004, 0x4 inside nomem).




Character output device ``dprinter``
------------------------------------

The character output device simulates a simple character printer or a serial console.

Initialization parameters: ``address``
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

``address``
   Physical address of the printer register

Registers
^^^^^^^^^

.. csv-table:: ``dprinter`` programming registers
   :header: Offset, Size, Name, Operation, Description

   "+0",4,character,read,"(ignored)"
   ,,,write,"Character to be printed on the standard output of MSIM"



Commands
^^^^^^^^

``help [cmd]``
   Print a help text to the specified command or a list of allowed commands.
``info``
   Print basic configuration information (register address).
``stat``
   Print printer statistics (number of characters printed).
``redir filename``
   Redirect the output to the file specified.
``stdout``
   Redirect the output to the standard output.

Example
^^^^^^^

Example of the ``info`` command:

.. code:: msim

   [msim] add dprinter printer 0x10000000
   [msim] printer info
   address:0x01000000
   [msim]

Example of the ``stat`` command:

.. code:: msim

   [msim] printer stat
   count:11385
   [msim]

Example of a simple output implementation in the MIPS code:

.. code:: c

    /*
     * VIDEOADDR is the address of the memory-mapped register of dprinter.
     * It has to correspond with the definition in the configuration file.
     *
     * Configuration file always contains physical addresses as we are
     * configuring the hardware. Here we need to have virtual address
     * as C code cannot access physical addresses directly.
     */
    #define VIDEOADDR 0x90000000

    /* Write one character on the screen. */
    void putchar(char c) {
        *((volatile char *) VIDEOADDR) = c;
    }

    /* Write a NULL-terminated string on the screen. */
    void putstring(char* c) {
        while (*c) {
            *((volatile char *) VIDEOADDR) = *c;
            c++;
        }
    }




Character input device ``dkeyboard``
------------------------------------

The character input device simulates a keyboard connected to the machine.
When a key is pressed, the keyboard asserts an interrupt and the ASCII key
code can be read from the memory-mapped register.
Any read operation on the register automatically deasserts the pending
interrupt.

Initialization parameters: ``address`` ``intno``
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

``address``
   Physical address of the keyboard register.
``intno``
   Interrupt number which will be asserted on keypress.

Registers
^^^^^^^^^

.. csv-table:: ``dkeyboard`` programming registers
   :header: Offset, Size, Name, Operation, Description

   "+0",4,keycode,read,"Key code of the pressed key (any read operation deasserts the pending interrupt)"
   ,,,write,"(ignored)"

Commands
^^^^^^^^

``help [cmd]``
   Print a help on the command specified or a list of available commands.
``info``
   Print configuration information (register address, interrupt number and a keycode pending).
``stat``
   Print device statistics (number of interrupts, pressed keys and overrun keys).
``gen keycode``
   Synthetically generates a key press event.


Examples
^^^^^^^^

The following command adds a keyboard ``kb`` to the machine.
The keyboard register is mapped physical address 0x10000000.

.. code:: msim

   [msim] add dkeyboard kb 0x1000000
   [msim]

Example of the ``info`` command:

.. code:: msim

   [msim] kb info
   address:0x10000000 intno:3 regs(key:0x00 ig:0)
   [msim]

Example of the ``stat`` command.

.. code:: msim

   [msim] kb stat
   intrc:11 keycount:11 overrun:0
   [msim]




Block device ``ddisk``
----------------------

The block device simulates a simple hard disk with DMA capabilities.
The device can be accesses by linearly ordered 512 B-sized sectors.
The device allows to access the contents of a file from the host system
running MSIM.

Initialization parameters: ``address`` ``intno``
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

``address``
   Physical address of the hard disk register.
``intno``
   DMA Interrupt number.
``cpuname``
   Name of the CPU device to which interrupts will be sent.

Registers
^^^^^^^^^

.. csv-table:: ``ddisk`` programming registers
    :header: Offset, Size, Name, Operation, Description
    :widths: auto

    "+0",4,"DMA buffer address (lower 32 bits)",read,"
    Get the current physical address inside the DMA buffer (lower 32 bits).

    This register is updated by the device during the operation and points at
    the position where the hardware is currently reading/writing the data from/to the disk.
    Therefore, reading the register is practical only for debugging.
    "
    ,,,write,"
    Set the physical address of the DMA buffer (lower 32 bits).

    * performing a read operation will store the data read from the block device to this buffer
    * performing a write operation will fetch the data to be written to the block device from this buffer
    "
    "+4",4,"sector number",read,"
    Get the current sector number
    "
    ,,,write,"
    Set the sector number which be used by the next **read** or **write** operation
    "
    "+8",4,"status/command",read,"
    Get a bitfield representing the current status of the device:

    .. csv-table::
        :header: 31 30 29 28 27 26 25 24 23 22 21 20 19 18 17 16 15 14 13 12 11 10 9 8 7 6 5,4,3,2,1 0

        r1,b,e,i,r0

    ``r0``, ``r1``
        (reserved)
    ``b``
        0: the device is not busy
        1: the device is busy
    ``e``
        0: no error
        1: the previous operation caused an error
    ``i``
        0: no DMA interrupt pending
        1: DMA interrupt pending
    "
    ,,,write,"
    Set a bitfield representing requested operation:

    .. csv-table::
        :header: 31 30 29 28 27 26 25 24 23 22 21 20 19 18 17 16 15 14 13 12 11 10 9 8 7 6 5 4 3,2,1,0

        r,i,w,r

    ``r0``
        (reserved)
    ``i``
        if set to 1 then the DMA interrupt is deasserted
    ``w``
        if set to 1 then a write operation is initiated
        (fetching the data from the DMA buffer and writing it to the sector set)
    ``r``
        if set to 1 then a read operation is initiated
        (reading the data from the sector set and storing it to the DMA buffer)

    initiating both read and write operation at the same time
    results with an error
    "
    "+12",4,"disk size (lower 32 bits)",read,"
    Get the size of the block device in bytes (lower 32 bits)
    "
    ,,,write,"(ignored)"
    "+16",4,"DMA buffer address (higher 4 bits)",read/write,"
    Higher 4 bits for DMA physical address.
    See description of **DMA buffer address (lower 32 bits)** for further details.
    "
    "+20",4,reserved,read/write,"
    (Reserved for future extensions)
    "
    "+24",4,"disk size (higher 32 bits)",read/write,"
    Higher 32 bits of block device size in bytes.
    See description of **disk size (lower 32 bits)** for further details.
    "

Commands
^^^^^^^^

``help [cmd]``
   Print a help on the command specified or a list of available commands.
``info``
   Print the device information.
``stat``
   Print device statistics.
``generic size``
   Allocate a block device of the given size from host memory.
``fmap name``
   Map the block device to a file specified.
``fill [value]``
   Fill the block device with zeros or the specified word value.
``load fname``
   Load the contents of the block device from a file specified.
``save fname``
   Save the contents of the block device to a file specified.




Interprocessor communication device ``dorder``
----------------------------------------------

This device allows to obtain a processor serial number in a multiprocessor
configuration and asserting an interprocessor interrupt on a specified processor.

Initialization parameters: ``address`` ``intno``
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

``address``
   Physical address of the device register.
``intno``
   Interprocessor communication interrupt number.

Registers
^^^^^^^^^

.. csv-table:: ``dorder`` programming registers
    :header: Offset, Size, Name, Operation, Description
    :widths: auto

    +0,4,processor number,read,"
    Get the unique number of the processor performing the read operation
    "
    ,,interrupt up,write,"
    Setting any bit causes an interrupt pending on the processor specified by
    the bit index
    "
    +4,4,interrupt down,read,"(ignored)"
    ,,,write,"
    Setting any bit acknowledges an interrupt pending on the processor
    specified by the bit index (the interrupt is deasserted)
    "

Commands
^^^^^^^^

``help [cmd]``
   Print a help on the command specified or a list of available commands.
``info``
   Print configuration information (register address and interrupt number).
``stat``
   Print device statistics (number of interrupts).
``synchup mask``
   Simulate a write operation on the "interrupt up" register.
``synchdown mask``
   Simulate a write operation on the "interrupt down" register.

.. _examples-5:

Examples
^^^^^^^^

The following example adds a new ``dorder`` device named ``order`` and
maps its register on the physical address 0x10000000.

.. code:: msim

   [msim] add dorder order 0x1000000
   [msim]

Simple usage in MIPS code:

.. code:: c

    /* ORDER is the address of the memory-mapped register of dorder.
     * It has to correspond with the definition in the configuration file.
     */
    #define ORDER 0x90000000

    /* Get current CPU identification. */
    unsigned int cpu_id(void) {
        return *((volatile unsigned int *) ORDER);
    }

    /* Send interprocessor interrupt to the given CPU */
    void cpu_send_ipi(unsigned int id) {
        *((volatile unsigned int *) ORDER) = (1 << id);
    }

    /* Send interprocessor interrupt to all CPUs */
    void cpu_send_ipi_all(void) {
        *((volatile unsigned int *) ORDER) = 0xffffffff;
    }

    /* Deassert interprocessor interrupt for the given CPU */
    void cpu_ack_ipi(unsigned int id) {
        *((volatile unsigned int *) (ORDER + 4)) = (1 << id);
    }




Real-time clock ``dtime``
-------------------------

This device passes the system time of the host machine to the simulated environment.

Initialization parameters: ``address``
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

``address``
   Physical address of the device register.

Registers
^^^^^^^^^

.. table:: ``dtime`` programming registers

   +-----------------------+-----------------------+-----------------------+-----------------------+-----------------------+
   | Offset                | Size                  | Name                  | Operation             | Description           |
   +=======================+=======================+=======================+=======================+=======================+
   | +0                    | 4                     | seconds               | read                  | number of seconds     |
   |                       |                       |                       |                       | since the epoch,      |
   |                       |                       |                       |                       | i. e. 00:00:00        |
   |                       |                       |                       |                       | January 1st 1970 UTC  |
   |                       |                       |                       |                       | (equivalent to the    |
   |                       |                       |                       |                       | ``tv_sec`` field      |
   |                       |                       |                       |                       | returned by POSIX     |
   |                       |                       |                       |                       | ``gettimeofday()``    |
   |                       |                       |                       |                       | function)             |
   +-----------------------+-----------------------+-----------------------+-----------------------+-----------------------+
   |                       |                       |                       | write                 | (ignored)             |
   +-----------------------+-----------------------+-----------------------+-----------------------+-----------------------+
   | +4                    | 4                     | useconds              | read                  | number of             |
   |                       |                       |                       |                       | microseconds past the |
   |                       |                       |                       |                       | number of seconds     |
   |                       |                       |                       |                       | since the epoch       |
   |                       |                       |                       |                       | (equivalent to the    |
   |                       |                       |                       |                       | ``tv_usec`` field     |
   |                       |                       |                       |                       | returned by POSIX     |
   |                       |                       |                       |                       | ``gettimeofday()``    |
   |                       |                       |                       |                       | function)             |
   +-----------------------+-----------------------+-----------------------+-----------------------+-----------------------+
   |                       |                       |                       | write                 | (ignored)             |
   +-----------------------+-----------------------+-----------------------+-----------------------+-----------------------+
   | Offset                | Size                  | Name                  | Operation             | Description           |
   +-----------------------+-----------------------+-----------------------+-----------------------+-----------------------+
   | +0                    | 8                     | time                  | read                  | number of seconds and |
   |                       |                       |                       |                       | microseconds since    |
   |                       |                       |                       |                       | the epoch, i. e.      |
   |                       |                       |                       |                       | 00:00:00 January 1st  |
   |                       |                       |                       |                       | 1970 UTC              |
   |                       |                       |                       |                       |                       |
   |                       |                       |                       |                       | bits ``0`` – ``31``   |
   |                       |                       |                       |                       |    equivalent to the  |
   |                       |                       |                       |                       |    ``tv_sec`` field   |
   |                       |                       |                       |                       |    returned by POSIX  |
   |                       |                       |                       |                       |    ``gettimeofday()`` |
   |                       |                       |                       |                       |    function           |
   |                       |                       |                       |                       | bits ``32`` – ``63``  |
   |                       |                       |                       |                       |    equivalent to the  |
   |                       |                       |                       |                       |    ``tv_usec`` field  |
   |                       |                       |                       |                       |    returned by POSIX  |
   |                       |                       |                       |                       |    ``gettimeofday()`` |
   |                       |                       |                       |                       |    function           |
   +-----------------------+-----------------------+-----------------------+-----------------------+-----------------------+
   |                       |                       |                       | write                 | (ignored)             |
   +-----------------------+-----------------------+-----------------------+-----------------------+-----------------------+

Commands
^^^^^^^^

``help [cmd]``
   Print a help on the command specified or a list of available commands.
``info``
   Print configuration information (assigned register address).
``stat``
   Print device statistics (none).




CAN controller ``dcan``
-----------------------

The ``dcan`` device emulates a simplified CAN (Controller Area Network)
controller operating at the object layer.  Multiple ``dcan`` instances placed
on the same named bus can exchange CAN frames.  Each controller has four
mailboxes, which can be configured for transmission or reception.

Initialization parameters: ``address`` ``intno`` ``[bus]``
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

``address``
   Physical address of the register block (13 registers, 52 bytes), aligned to 8 bytes.
``intno``
   Interrupt number asserted when a frame is received.
``bus``
   Name of the CAN bus to join (default: ``default``).

Registers
^^^^^^^^^

.. csv-table:: ``dcan`` programming registers
   :header: Offset, Size, Name, Operation, Description

   "+0x00",4,MASTER,read/write,"Master control register.

   - bit 0 (ENABLE): enable the controller
   - bit 1 (RESET): reset the controller; clears all state
   - bit 2 (INT_ENABLE): assert the interrupt while INT_PENDING is set in STATUS
   - bit 3 (LOOPBACK): enable loopback mode (TX frames are also delivered to own RX queue)
   "
   "+0x04",4,STATUS,read,"Status register.

   - bit 0 (BUSY): the controller is processing a reset; after requesting a reset, wait until the bit is 0 before using the controller
   - bit 1 (ERROR): an error occurred
   - bit 2 (INT_PENDING): interrupt is pending
   - bit 3 (RX_AVAIL): one or more received frames are queued
   - bit 4 (TX_DONE): last transmission completed successfully
   "
   ,,,write,"Writing a 1 to INT_PENDING or TX_DONE clears the bit (W1C).  The other bits are read-only."
   "+0x08",4,MB_CONFIG,read/write,"Mailbox configuration.

   - bit 0 (TX): mailbox is configured for transmission
   - bit 1 (RX): mailbox is configured for reception
   - bit 2 (ACTIVE): mailbox is active
   "
   "+0x0C",4,MB_DATA_LO,read,"In TX mode: returns the last written TX value.  In RX mode: dequeues the head frame from the RX queue and returns its low 4 data bytes, undefined if the queue is empty."
   ,,,write,"In TX mode with ACTIVE set: writing this register triggers frame transmission onto the bus."
   "+0x10",4,MB_DATA_HI,read/write,"High 32 bits of frame data (bytes 4–7).  In TX mode: write before MB_DATA_LO.  In RX mode: valid for the frame returned by the last read of MB_DATA_LO, so read MB_DATA_LO first."
   "+0x14",4,MB_ID,read,"In TX mode: returns the last written value.  In RX mode: returns the identifier of the first frame in the RX queue, undefined if the queue is empty."
   ,,,write,"Identifier of the frame to send.  Standard 11-bit IDs use bits 10:0.  Set bit 31 (EFF) for 29-bit extended frames.  Set bit 30 (RTR) for remote transmission requests."
   "+0x18",4,MB_DLC,read,"In TX mode: returns the last written value.  In RX mode: returns the data length code of the first frame in the RX queue, undefined if the queue is empty."
   ,,,write,"Data length code (0–8) of the frame to send."
   "+0x1C",4,MB_FILTER,read/write,"RX ID filter value.  Only frames where ``(frame_id & MB_FMASK) == (MB_FILTER & MB_FMASK)`` are accepted into the RX queue."
   "+0x20",4,MB_FMASK,read/write,"RX ID filter mask.  Each set bit selects a bit position that must match between the incoming frame ID and MB_FILTER.  Set to 0x7FF for exact 11-bit match, or 0 to accept all frames (default)."
   "+0x24",4,MB_SELECT,read/write,"Active mailbox selector (0–3).  All accesses to mailbox registers (MB_CONFIG through MB_FMASK, MB_LAST_ID, and MB_LAST_DLC) operate on the selected mailbox.  Each mailbox has independent config, data, ID, DLC, filter, and RX queue.  Defaults to 0.  Writes of values >= 4 are ignored."
   "+0x28",4,NODE_ID,read,"Node identifier, equal to the interrupt number."
   "+0x2C",4,MB_LAST_ID,read,"Identifier of the frame returned by the last read of MB_DATA_LO, in the same format as MB_ID."
   "+0x30",4,MB_LAST_DLC,read,"Data length code of the frame returned by the last read of MB_DATA_LO."

Receiving frames
^^^^^^^^^^^^^^^^

A received frame is stored in the queue of every mailbox configured as
RX | ACTIVE with a matching filter. Each queue has room for 8 frames, which
are kept in the order of arrival. When the queue is full, new frames are
dropped.

If the controller is not enabled or no mailbox is configured as RX | ACTIVE,
the frame is stored in mailbox 0 without using the filter, and RX_AVAIL is
set in STATUS. This allows test configurations to send frames before the
program starts, but a reset of the controller discards all stored frames. Real
CAN controllers do not receive frames in this state, so drivers must not rely
on it. Enable the controller and configure a mailbox before receiving frames.

Commands
^^^^^^^^

``help [cmd]``
   Display a help text for the specified command or a list of available commands.
``info``
   Display controller configuration (address, interrupt, bus, register values).
``stat``
   Display the numbers of sent, received, and waiting frames, followed by the statistics of all CAN buses.

Examples
^^^^^^^^

Add two CAN controllers on a shared bus:

.. code:: msim

   [msim] add dcan can0 0x91000000 1 default
   [msim] add dcan can1 0x92000000 2 default

A simple driver to transmit a CAN frame:

.. code:: c

   #define CAN_BASE    0x91000000
   #define MASTER      (*(volatile uint32_t *)(CAN_BASE + 0x00))
   #define STATUS      (*(volatile uint32_t *)(CAN_BASE + 0x04))
   #define MB_CONFIG   (*(volatile uint32_t *)(CAN_BASE + 0x08))
   #define MB_DATA_LO  (*(volatile uint32_t *)(CAN_BASE + 0x0C))
   #define MB_ID       (*(volatile uint32_t *)(CAN_BASE + 0x14))
   #define MB_DLC      (*(volatile uint32_t *)(CAN_BASE + 0x18))

   /* Reset and enable */
   MASTER = 0x02;                /* RESET */
   while (STATUS & 0x01) {}      /* wait for BUSY to clear */
   MASTER = 0x01;                /* ENABLE */

   /* Configure for TX */
   MB_CONFIG = 0x05;             /* TX | ACTIVE */

   /* Send a frame */
   MB_ID     = 0x1A5;            /* standard 11-bit ID */
   MB_DLC    = 4;
   MB_DATA_LO = 0xCAFEBABE;     /* triggers TX */




SocketCAN bridge ``dsocketcan``
-------------------------------

The ``dsocketcan`` device bridges an MSIM CAN bus with a Linux SocketCAN
interface.  Frames received from the SocketCAN socket are forwarded onto
the MSIM bus; frames received from the MSIM bus are written to the socket.
This enables communication with external CAN tools (``candump``,
``cansend``, ``can-utils``) or real CAN hardware via a Linux host.

This device is only available on Linux and requires MSIM to be started with
the ``-n`` option, which allows non-deterministic devices.

The bridge limits the rate of frames from the interface, so that a simulated
program has time to read each frame. The limit is one frame in 4096 simulation
cycles, and the remaining frames wait in the socket.

Initialization parameters: ``interface`` ``[bus]``
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

``interface``
   Name of the SocketCAN network interface (e.g. ``vcan0``, ``can0``).
``bus``
   Name of the MSIM CAN bus to join (default: ``default``).

Commands
^^^^^^^^

``help [cmd]``
   Display a help text for the specified command or a list of available commands.
``info``
   Display bridge configuration (interface, bus).
``stat``
   Display the numbers of transferred frames.

Examples
^^^^^^^^

Set up a virtual CAN interface on the Linux host and bridge it into MSIM:

.. code:: bash

   # On the Linux host:
   sudo ip link add dev vcan0 type vcan
   sudo ip link set up vcan0

.. code:: msim

   [msim] add dsocketcan bridge0 vcan0 default

Now ``cansend vcan0 1A5#CAFEBABE`` from the host will deliver the frame
to all ``dcan`` controllers on the ``default`` bus inside MSIM.




Virtual CAN node ``dvcan``
--------------------------

The ``dvcan`` device is a software-only CAN bus participant with no
CPU-visible registers.  It is useful for testing bus communication without
requiring a second CPU-driven controller.

Three operating modes are available:

``passive``
   The node silently receives frames and counts them.
``echo``
   Every received frame is immediately retransmitted onto the bus, except
   echoes from other nodes.
   Since the echo node is a different bus participant, the original sender
   sees the echoed frame as an incoming RX frame.
``periodic``
   A fixed frame is transmitted at regular intervals.

Initialization parameters: ``bus`` ``[mode]`` ``[id data_lo dlc period]``
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

``bus``
   Name of the CAN bus to join.
``mode``
   Operating mode: ``passive`` (default), ``echo``, or ``periodic``.
``id``
   (periodic only) CAN frame ID for the periodic frame.
``data_lo``
   (periodic only) Low 32 bits of frame data.
``dlc``
   (periodic only) Data length code (0–8).
``period``
   (periodic only) Transmission interval in units of 4096 simulation cycles,
   at least 1.

Commands
^^^^^^^^

``help [cmd]``
   Display a help text for the specified command or a list of available commands.
``info``
   Display node state (bus, mode, TX/RX counts).
``log``
   Enable or disable printing of transmitted and received frames.
``send id data_lo dlc [data_hi]``
   Transmit a single frame onto the bus.
   Set bit 31 of ``id`` for an extended frame.

Examples
^^^^^^^^

Add an echo node that mirrors every frame back onto the bus:

.. code:: msim

   [msim] add dvcan echo0 default echo

Add a virtual sensor that sends a frame every 40960 simulation cycles:

.. code:: msim

   [msim] add dvcan sensor0 default periodic 0x200 0xDEAD0001 4 10




SocketCAN Integration Guide
---------------------------

This guide explains how to connect MSIM's internal CAN bus to the Linux
SocketCAN subsystem so that frames can be exchanged with external tools
and real CAN hardware.

Overview
^^^^^^^^

The ``dsocketcan`` device creates a bidirectional bridge between an MSIM
CAN bus and a Linux network interface of type ``can`` or ``vcan``.

.. code::

   ┌────────────────────────────┐
   │         MSIM               │
   │  dcan ─┐                   │
   │  dcan ─┤── CAN bus ──────── dsocketcan ── Linux SocketCAN interface
   │  dvcan ─┘                  │
   └────────────────────────────┘

The bridge is non-deterministic by nature (it reads from a real network
socket), so MSIM must be started with the ``-n`` option.

Prerequisites
^^^^^^^^^^^^^

The following Linux kernel modules and user-space tools must be available:

* ``vcan`` kernel module (for virtual CAN) or a physical CAN adapter
* ``iproute2`` (``ip link`` command)
* ``can-utils`` package (``cansend``, ``candump``, ``cangen``)

Virtual CAN (vcan) setup
^^^^^^^^^^^^^^^^^^^^^^^^

Virtual CAN interfaces exist entirely in software and require no hardware.
They are ideal for development and testing.

.. code:: bash

   # Load the vcan kernel module
   sudo modprobe vcan

   # Create and bring up a virtual interface
   sudo ip link add dev vcan0 type vcan
   sudo ip link set up vcan0

   # Verify (optional)
   ip link show vcan0

To remove the interface when done:

.. code:: bash

   sudo ip link delete vcan0

Connecting MSIM to vcan0
^^^^^^^^^^^^^^^^^^^^^^^^^

Add the bridge device to ``msim.conf`` (or at the MSIM prompt):

.. code:: msim

   add dsocketcan bridge0 vcan0 default

Or from the MSIM interactive prompt after starting MSIM with ``-i -n``:

.. code:: bash

   msim -i -n

.. code:: msim

   [msim] add dsocketcan bridge0 vcan0 default

Sending frames from the Linux host into MSIM
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Use ``cansend`` from the ``can-utils`` package:

.. code:: bash

   # Standard frame: ID=0x1A5, DLC=4, data=CA FE BA BE
   cansend vcan0 1A5#CAFEBABE

   # Extended frame (EFF): use the 29-bit ID with '#' notation
   cansend vcan0 1ABCDEF0#DEADBEEF

The frame appears on the MSIM ``default`` bus and is received by any
``dcan`` or ``dvcan`` controller registered on that bus.

Monitoring MSIM frames on the Linux host
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. code:: bash

   # Show all frames passing through vcan0
   candump vcan0

   # Continuous frame generator (stress test)
   cangen vcan0 -I 100 -L 4 -D FFFFFFFF

Connecting to real CAN hardware
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Replace ``vcan0`` with the actual interface name, e.g. ``can0``:

.. code:: bash

   # Configure a PEAK USB adapter at 500 kbit/s
   sudo ip link set can0 type can bitrate 500000
   sudo ip link set up can0

.. code:: msim

   add dsocketcan bridge0 can0 default

The same ``cansend`` / ``candump`` workflow applies.  Frames sent from
MSIM appear on the physical CAN bus and vice-versa.

Full example: MSIM ↔ vcan0 with a dcan receiver
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

1. Prepare the host:

   .. code:: bash

      sudo modprobe vcan
      sudo ip link add dev vcan0 type vcan
      sudo ip link set up vcan0

2. Add to ``msim.conf``:

   .. code:: msim

      add dcan can0 0x91000000 1 default
      add dsocketcan bridge0 vcan0 default

3. In the simulated kernel, configure ``can0`` in receive mode and poll
   ``STATUS_RX_AVAIL``.

4. From the Linux host:

   .. code:: bash

      cansend vcan0 042#DEADBEEF

5. The kernel reads frame ID=0x42, data=0xDEADBEEF from ``can0``.


CAN Bus Troubleshooting Guide
------------------------------

This section covers common problems encountered when using the MSIM CAN
bus emulation and how to resolve them. The examples use the register
definitions from the driver example of the ``dcan`` device.

No frames received (STATUS_RX_AVAIL never set)
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

**Symptom:** The kernel polls ``STATUS_RX_AVAIL`` but it never becomes 1.

**Possible causes and fixes:**

1. *Controller reset after receiving the frame.*  Writing RESET to
   ``MASTER`` discards all stored frames.  Reset the controller before
   other devices send frames:

   .. code:: c

      MASTER = 0x02;                /* RESET */
      MB_CONFIG = 0x06;             /* RX | ACTIVE */
      MASTER = 0x01;                /* ENABLE */

2. *Filter mismatch.*  If ``MB_FILTER`` and ``MB_FMASK`` are set, only
   frames whose ID satisfies ``(id & mask) == (filter & mask)`` are
   accepted.  Check with ``can0 info`` at the MSIM prompt.

3. *Sender not on the same bus.*  Verify that all ``dcan`` and ``dvcan``
   devices use the same bus name in ``msim.conf``.

4. *Wrong address.*  The base address in the kernel must match the one
   in ``msim.conf``.  Cross-check ``add dcan can0 0x91000000 ...`` with
   ``#define CAN_BASE 0x91000000``.

Frames arrive but data is wrong
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

**Symptom:** ``STATUS_RX_AVAIL`` is set and ``MB_ID`` is correct, but
``MB_DATA_LO`` returns unexpected bytes.

**Possible causes and fixes:**

1. *TX vs RX mailbox.*  Reading ``MB_DATA_LO`` from a TX-configured
   mailbox returns the last value written for transmission, not a received frame.
   Use separate mailboxes for TX and RX, or read only from an RX mailbox.

2. *Data endianness.*  ``MB_DATA_LO`` holds bytes 0–3 packed
   little-endian: ``data[0] | (data[1]<<8) | (data[2]<<16) | (data[3]<<24)``.
   The high word is in ``MB_DATA_HI`` (offset +0x10).

3. *DLC too small.*  Only the first DLC bytes of the data are valid.
   Check ``MB_LAST_DLC`` (offset +0x30) after reading ``MB_DATA_LO``.

4. *Frame in a different mailbox.*  ``STATUS_RX_AVAIL`` is set if any
   mailbox contains a frame.  Frames received before enabling the controller
   and configuring an RX mailbox are in mailbox 0, see the description of
   the ``dcan`` device.

TX_DONE never set
^^^^^^^^^^^^^^^^^

**Symptom:** Polling ``STATUS_TX_DONE`` (bit 4) never returns 1.

**Fix:** ``STATUS_TX_DONE`` is only set when MB_CONFIG has
``MB_CONFIG_TX | MB_CONFIG_ACTIVE`` and a frame is sent.  Ensure the
mailbox is in TX mode:

.. code:: c

   MB_CONFIG = 0x05;                /* TX | ACTIVE */
   MB_ID = 0x1A5;
   MB_DLC = 4;
   MB_DATA_LO = 0xCAFEBABE;         /* triggers TX */
   while (!(STATUS & 0x10)) {}      /* wait for TX_DONE */
   STATUS = 0x10;                   /* clear TX_DONE (W1C) */

SocketCAN bridge drops frames
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

**Symptom:** Frames sent from the Linux host do not appear inside MSIM,
or MSIM frames do not appear with ``candump``.

**Possible causes and fixes:**

1. *Missing ``-n`` option.*  The ``dsocketcan`` device receives frames at
   times that depend on the host, so MSIM does not add the device unless it
   is started with ``-n``.

2. *Interface is down.*  Run ``ip link show vcan0`` and check the state.
   Bring it up with ``sudo ip link set up vcan0``.

3. *Wrong interface name.*  The name passed to ``add dsocketcan`` must
   exactly match the interface (e.g. ``vcan0``, not ``vcan``).

4. *Permission denied.*  SocketCAN sockets require the user to have
   ``CAP_NET_RAW`` capability or the interface must be accessible.  Try
   running MSIM with ``sudo`` for testing, or adjust udev rules.

5. *Too many waiting frames.*  When the simulation is slower than the sender,
   frames wait in the socket, and the Linux kernel discards new frames when
   the receive buffer is full.  MSIM requests a buffer of 2 MiB, but the
   kernel limits the size.  To raise the limit, run
   ``sudo sysctl -w net.core.rmem_max=2097152`` before starting MSIM.

6. *Interface not accepting frames.*  Frames from MSIM that the interface
   does not accept are included in the number of dropped frames, which the
   ``stat`` command of ``dcan`` displays for each bus.

Loopback test fails (no frame received after TX)
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

**Symptom:** In loopback mode the kernel sends a frame but STATUS never
shows RX_AVAIL.

**Fix:** Loopback requires ``MASTER_LOOPBACK`` (bit 3) set alongside
``MASTER_ENABLE``.  The mailbox must also be in TX mode when sending the
frame.  To read the received frame from the same mailbox, switch the
mailbox to RX mode:

.. code:: c

   MASTER = 0x02;                   /* RESET */
   MASTER = 0x09;                   /* ENABLE | LOOPBACK */
   MB_CONFIG = 0x05;                /* TX | ACTIVE */
   MB_ID = 0x42;
   MB_DLC = 4;
   MB_DATA_LO = 0xCAFEBABE;         /* triggers TX and loopback to RX */
   MB_CONFIG = 0x06;                /* RX | ACTIVE */
   while (!(STATUS & 0x08)) {}      /* wait for RX_AVAIL */
   uint32_t data = MB_DATA_LO;

Interactive debugging with MSIM commands
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

All CAN devices expose commands for live inspection:

.. code:: msim

   [msim] can0 info       # mailbox states, filter, queue depth
   [msim] can0 stat       # TX/RX frame counters, bus statistics
   [msim] dvcan0 log      # toggle per-frame logging (TX and RX)
   [msim] dvcan0 send 0x100 0xDEADBEEF 4   # inject a frame interactively

Step the simulation one tick and re-inspect:

.. code:: msim

   [msim] step            # advance by one instruction
   [msim] can0 info


CPU cycle counter ``dcycle``
----------------------------

This device returns a 64-bit CPU cycle counter.

Initialization parameters: ``address``
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

``address``
   Physical address of the device register.

Registers
^^^^^^^^^

.. table:: ``dcycle`` programming registers (32 bit registers)

   ====== ==== ======================= ========= =================================================================
   Offset Size Name                    Operation Description
   ====== ==== ======================= ========= =================================================================
   +0     4    cycles (lower 32 bits)  read      number of CPU cycles since device initialization (lower 32 bits)
   \                                   write     (ignored)
   +4     4    cycles (higher 32 bits) read      number of CPU cycles since device initialization (higher 32 bits)
   \                                   write     (ignored)
   ====== ==== ======================= ========= =================================================================


.. table:: ``dcycle`` programming registers (64 bit register)

   ====== ==== ======================= ========= =================================================================
   Offset Size Name                    Operation Description
   ====== ==== ======================= ========= =================================================================
   Offset Size Name                    Operation Description
   +0     8    cycles (64 bits)        read      number of CPU cycles since device initialization
   \                                   write     (ignored)
   ====== ==== ======================= ========= =================================================================


Commands
^^^^^^^^

``help [cmd]``
   Print a help on the command specified or a list of available commands.
``info``
   Print configuration information (assigned register address).
``stat``
   Print device statistics (current cycle counter).




LCD display ``dlcd``
--------------------

The LCD display device simulates a simplified version of the `HD44780U <https://cdn.sparkfun.com/assets/9/5/f/7/b/HD44780.pdf>`_
character LCD display with memory-mapped control and data registers.

Initialization parameters: ``cols`` ``rows`` ``address``
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

``cols``
   Number of columns, or characters per row. Typical values are 16 or 20.

``rows``
   Number of rows. Typical values are 2 or 4.

``address``
   Physical address of the device register.

Registers
^^^^^^^^^

Offsets in the following tables are bits relative to the base address specified.

.. table:: ``data`` register

   ====== ==== ======================= ========= =================================================================
   Offset Size Name                    Operation Description
   ====== ==== ======================= ========= =================================================================
   +0     8    Data                    read      (not used)
   \                                   write     Write a character/command to the display
   ====== ==== ======================= ========= =================================================================


.. table:: ``control`` register

    ====== ==== ======================= ========= =================================================================
    Offset Size Name                    Operation Description
    ====== ==== ======================= ========= =================================================================
    +8     1    RS (Register Select)    read      (not used)
    \                                   write     Selects the purpose of the data register: 0: command register, 1: data register
    +9     1    RW (Read/Write)         read      (not used)
    \                                   write     0 = write to the display, 1 = read from the display (not supported)
    +10    1    E (Enable)              read      (not used)
    \                                   write     Causes the display to process the data written to the data register. This happens on a falling edge.
    +11    5    Reserved                read      Reserved
    \                                   write     Reserved
    ====== ==== ======================= ========= =================================================================


Commands
^^^^^^^^

``help [cmd]``
    Print a help on the command specified or a list of available commands.
``info``
    Print configuration information (number of columns, number of rows, assigned register address).
