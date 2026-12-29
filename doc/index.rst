MSIM
====

MSIM is a light-weight simulator of computers with MIPS R4000 and RISC-V
processors. It is used for education and research purposes, mainly to
teach the construction and implementation of operating systems.
The following features are available:

- MIPS R4000 CPU

  - full memory management (TLB)
  - multiprocessor support
  - the instruction set is restricted to 32 bits
  - CPU cache is not simulated

- RISC-V RV32IMA CPU

  - A extension
  - M extension
  - Supervisor and User modes
  - multiprocessor support
  - cache is not simulated
  - Sv32 virtual address translation with TLB simulation

- RISC-V RV64IMA CPU

  - A extension
  - M extension
  - Supervisor and User modes
  - multiprocessor support
  - cache is not simulated
  - Sv39 virtual address translation with TLB simulation

- simple debugging features (including disassembling, register content dump)
- several simple hardware devices
- simulated CAN bus, which can be connected to CAN interfaces of a Linux host
- various hardware-manipulating commands
- widely configurable memory mapping of devices
- script-like start-up configuration file


MSIM is distributed with source code under the GNU GPL license to allow
users to modify it and works in most POSIX-compliant environments
(mainly GNU/Linux and Mac OS X, but it can also be compiled in Cygwin
or MinGW on Windows). See :doc:`installation instructions <reference/deployment>`.




Table of Contents
-----------------

.. toctree::
   :maxdepth: 2

   tutorial/index
   reference/index
   development
