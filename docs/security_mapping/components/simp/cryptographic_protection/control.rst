Cryptographic Protection
------------------------

SIMP supports hosts that run in Federal Information Processing Standard
(:term:`FIPS`) mode.  FIPS Publication 140-3, which supersedes FIPS 140-2, is
the U.S. Government standard for validating cryptographic modules.

FIPS mode is chosen when the operating system is installed, by booting the
installer with ``fips=1``.  The SIMP kickstart files stop with an error unless
the installer is booted with either ``fips=1`` or ``fips=0``.  Do not plan to
change the FIPS mode of an installed host.  On EL9, :program:`fips-mode-setup`
warns that enabling FIPS mode after installation is not recommended and that
disabling it is not supported.  EL10 has no tool to change it.

Set :code:`simp_options::fips` to match how your hosts were installed.

In FIPS mode, the system cryptographic policy is ``FIPS``, which limits the
algorithms that applications using the system cryptographic libraries can use.
To check whether a host is in FIPS mode, and which policy is active, run:

.. code-block:: bash

   cat /proc/sys/crypto/fips_enabled
   update-crypto-policies --show

References: :ref:`SC-13`
