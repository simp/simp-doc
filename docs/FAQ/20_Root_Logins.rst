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

SIMP's settings do not restrict ``root`` at the console:

* :file:`/etc/securetty` restricts ``root`` only through the ``pam_securetty``
  :term:`PAM` module. The EL8+ PAM stacks do not load it, and
  :pupmod:`simp/pam` does not add it. ``useradd::securetty_entries`` and the
  deprecated ``useradd::securetty`` edit :file:`/etc/securetty`, but they do
  not change who can log in.
* When ``pam::access`` manages :file:`/etc/security/access.conf`, it always
  puts an ``allow_local_root`` rule (``+:root:LOCAL``) first.
* In the account and session phases, the PAM stacks that :pupmod:`simp/pam`
  writes accept ``root`` before they reach ``pam_access``, so rules you add
  with ``pam::access::rule`` do not apply to ``root``. The exception is the
  account phase when ``pam::use_netgroups`` is ``true``, where
  ``pam_access`` runs first and the ``allow_local_root`` rule lets ``root``
  in.

SIMP has no setting that blocks ``root`` at the console. To block it, you have
to change the PAM configuration outside of SIMP. Test the change from a second
session before you log out, so that you can undo it if it locks you out.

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

Puppet restarts :program:`sshd` to apply the change only when it manages the
``sshd`` service, as it does under ``simp:defaults``. Otherwise, restart it
yourself after the Puppet run:

.. code-block:: bash

   systemctl restart sshd
