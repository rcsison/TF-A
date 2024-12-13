TF-A Build Instructions for Odyssey Platforms
=============================================

This section describes how to compile the Trusted Firmware-A (TF-A) project for Marvell's odyssey platforms.

Build Instructions
------------------
(1) Set the cross compiler

    .. code:: shell

        > export CROSS_COMPILE=

(2) Set PLAT=ody


(3) Clean previous build residuals (if any)

    .. code:: shell

        > make distclean

(4) Build TF-A
    .. code:: shell

        > BL33=/dev/null SPD=none bl2 bl31

Platform
--------
   Supported odyssey platform is ody.
