Cryptographic Protection
------------------------

On EL8+, the system cryptographic policy decides which ciphers, message
authentication code (MAC) algorithms and key exchange algorithms the SSH
daemon offers.  The policy overrides ``Ciphers``, ``MACs`` and
``KexAlgorithms`` lines in :file:`/etc/ssh/sshd_config`.  On a host in
:term:`FIPS` mode the policy is ``FIPS``, and on EL9 and EL10 that policy does
not allow ``hmac-sha1``.

To see the policy in force and the algorithms it gives the SSH daemon, run:

.. code-block:: bash

   update-crypto-policies --show
   cat /etc/crypto-policies/back-ends/opensshserver.config

To see the algorithms the SSH client uses for a host, run:

.. code-block:: bash

   ssh -G localhost | grep -E '^(ciphers|macs|kexalgorithms) '

The client takes its algorithms from the same policy, except for hosts that
match an :code:`ssh::client::host_config_entry`.  Each entry writes
``Ciphers`` and ``MACs`` lines, from its ``ciphers`` and ``macs`` parameters
or from lists built into the :pupmod:`simp/ssh` module, and those lines
replace the policy's lists for the hosts it matches.

References: :ref:`SC-13`
