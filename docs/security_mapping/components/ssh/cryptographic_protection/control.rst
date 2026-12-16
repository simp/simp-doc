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

The client takes its algorithms from the same policy, unless a ``ciphers`` or
``macs`` list is set in Puppet.  A list on an
:code:`ssh::client::host_config_entry` replaces the policy's list for the hosts
that entry matches.  :code:`ssh::client::ciphers` and :code:`ssh::client::macs`
do the same for every entry that does not set its own list.

References: :ref:`SC-13`
