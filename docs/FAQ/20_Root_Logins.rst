.. _faq-root-login:

Enabling ``root`` Logins
========================

On EL8+, SIMP does not stop ``root`` from logging in at the local console.
SIMP disables remote ``root`` logins over :term:`SSH` when the
``simp:defaults`` compliance profile is enforced (see
:ref:`SIMP Compliance Engine`), or when you set it in :term:`Hiera`.

Keeping in line with general best practice, log in as yourself and use
:command:`sudo` for privileged commands. However, there may be cases where you
need to log in as ``root`` for perfectly valid reasons.

Console Logins
--------------

``root`` can log in at the local console with its password, so the ``root``
password is what controls console access. Keep it set and protect it. The
console is also your way back in if SSH or :command:`sudo` access breaks.

SIMP has no setting that blocks ``root`` at the console (see
`pupmod-simp-pam#269`_). The ``useradd::securetty`` setting that
:command:`simp config` asks about does not block it either (see
`pupmod-simp-useradd#145`_ and `rubygem-simp-cli#266`_). To block it, you have
to change the :term:`PAM` configuration outside of SIMP. Test the change from a
second session before you log out, so that you can undo it if it locks you
out.

Enabling Remote SSH Logins
--------------------------

When the ``simp:defaults`` compliance profile is enforced, SIMP sets
``ssh::server::conf::permitrootlogin`` to ``false``, which writes
``PermitRootLogin no``. Otherwise, ``ssh::server::conf`` leaves
``PermitRootLogin`` as it is, and the operating system's setting applies. To
disable remote ``root`` logins without the profile, add the following to
Hiera:

.. code-block:: yaml

   ssh::server::conf::permitrootlogin: false

If you need to allow remote ``root`` logins over SSH (we **highly** advise
against this), add the following to Hiera instead. Your Hiera data overrides
the ``simp:defaults`` profile:

.. code-block:: yaml

   ssh::server::conf::permitrootlogin: true

When ``pam::use_netgroups`` is ``true``, ``pam_access`` also checks ``root``,
and the rules that ``pam::access`` writes by default let ``root`` in only from
local terminals. ``PermitRootLogin`` alone then does not let ``root`` log in
over SSH. Also add the following to Hiera, which adds the rule
``+:root:ALL`` to :file:`/etc/security/access.conf`:

.. code-block:: yaml

   pam::access::users:
     root:
       origins:
         - ALL

Puppet restarts :program:`sshd` to apply the change only when it manages the
``sshd`` service, as it does under ``simp:defaults``. Otherwise, restart it
yourself after the Puppet run:

.. code-block:: bash

   systemctl restart sshd

.. _pupmod-simp-pam#269: https://github.com/simp/pupmod-simp-pam/issues/269
.. _pupmod-simp-useradd#145: https://github.com/simp/pupmod-simp-useradd/issues/145
.. _rubygem-simp-cli#266: https://github.com/simp/rubygem-simp-cli/issues/266
