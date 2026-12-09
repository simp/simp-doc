.. _changelog-latest:
.. _changelog-7.0.0:

SIMP Community Edition (CE) 7.0.0
=================================

.. raw:: pdf

  PageBreak

.. contents::
  :depth: 2

.. raw:: pdf

  PageBreak


.. _changelog-7.0.0-os-compatibility:

OS compatibility
----------------

.. contents::
  :depth: 2
  :local:

This release supports the following operating systems on x86_64:

* AlmaLinux 8, 9 and 10
* CentOS Stream 9 and 10
* Oracle Linux 8, 9 and 10
* Red Hat Enterprise Linux 8, 9 and 10
* Rocky Linux 8, 9 and 10

.. todo::

   List the OS point releases this release is known to work with.

EL9 and EL10 support
^^^^^^^^^^^^^^^^^^^^

This release adds support for EL9 and EL10.

A few modules do not support EL10 yet:

* :pupmod:`simp/dhcp`: EL10 does not ship the ISC DHCP server, and the module
  cannot manage Kea, the DHCP server that EL10 ships instead.
* :pupmod:`simp/mate`
* :pupmod:`simp/vnc`: EL10 does not ship TigerVNC.
* :pupmod:`simp/x2go`

.. todo::

   Say whether an EL10 host can be a SIMP server.  A SIMP server needs a DHCP
   server for PXE installs, and EL10 has only Kea, which SIMP cannot manage
   yet (simp/pupmod-simp-dhcp#143).  Unless Kea support is in the release,
   EL10 is supported only for managed systems, and ``simp config`` and
   ``simp bootstrap`` refuse to set up an EL10 SIMP server.

AlmaLinux and Rocky Linux support
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

This release adds support for AlmaLinux and Rocky Linux 8, 9 and 10, alongside
Red Hat Enterprise Linux and Oracle Linux.

EL7 support has been removed
^^^^^^^^^^^^^^^^^^^^^^^^^^^^

EL7 reached the end of its maintenance on 2024-06-30, and is no longer
supported by SIMP CE.  No module in this release supports EL7, so catalogs for
EL7 systems may fail to compile.

If you require further support for EL7 systems, consider purchasing commercial
support.

CentOS Linux 8 and CentOS Stream 8 support has been removed
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

CentOS Linux 8 reached its end of life on 2021-12-31, and CentOS Stream 8 on
2024-05-31.  Neither is supported by this release.  Move these systems to
another EL8 distribution, or to a supported major release.

CentOS Stream 9 and 10 are supported.

.. _changelog-7.0.0-breaking-changes:

Breaking Changes
----------------

.. contents::
  :depth: 2
  :local:

.. todo::

   Add the remaining breaking changes.

.. _changelog-7.0.0-openvox:

SIMP runs on OpenVox instead of Puppet
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

SIMP 6.6.0 ran on Puppet 6 or 7.  This release runs on :term:`OpenVox` 9, the
community fork of Puppet maintained by Vox Pupuli.  The modules in this
release support OpenVox 8 and 9, and no longer support Puppet 6 or 7.

OpenVox ships its own packages, from its own repository at
https://yum.voxpupuli.org.  The Puppet repositories, including the ones that
earlier SIMP release RPMs set up, carry packages that conflict with them, so
disable those repositories before installing the OpenVox packages.  See
:ref:`changelog-7.0.0-rpm-updates` for the package names.

The commands, paths and service names do not change.  For example, the agent
is still :program:`puppet`, under :file:`/opt/puppetlabs`, and the server's
service is still ``puppetserver``.

OpenVox 8 and later include the changes that Puppet 8 made, which affect
manifests and Hiera data written for Puppet 6 or 7.  See `Upgrading from
Puppet 7 to Puppet 8`_ for the full list.  Among them:

* Agents no longer send the legacy facts, such as ``fqdn``, ``hostname``,
  ``domain`` and ``operatingsystem``.  Use the structured facts instead, such
  as ``networking.fqdn`` and ``os.name``.  Check your :file:`hiera.yaml`, Hiera
  data and :file:`site.pp`: a Hiera path that interpolates a legacy fact, such
  as ``hosts/%{::fqdn}.yaml``, no longer matches any file.  The
  :file:`hiera.yaml` and :file:`site.pp` in the SIMP environment skeleton use
  the structured facts.
* ``strict_variables`` is on and ``strict`` is ``error`` by default, so a
  manifest that reads an unknown variable, or does something that Puppet 7
  only warned about, fails to compile.
* The agent runs Ruby 4.0, and the server runs JRuby 10.  Check your own
  custom facts, functions, types and providers.

.. todo::

   Link to the upgrade guide for moving a SIMP 6.6.0 server and its agents to
   OpenVox 9 (simp/simp-doc#509).

.. _changelog-7.0.0-compliance-engine:

The Compliance Engine replaces simp/compliance_markup
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:pupmod:`simp/compliance_markup` has been removed from the release.  Its
:term:`Hiera backend` is replaced by the one in :pupmod:`simp/compliance_engine`,
which reads the same compliance profile data and enforces it in the same way,
through :term:`automatic parameter lookup`.  The ``simp`` package requires
:package:`pupmod-simp-compliance_engine`.

Upgrading the SIMP packages does not change the :file:`hiera.yaml`, Hiera data
or :file:`site.pp` of an existing environment.  Make these changes to it:

* Remove the :package:`pupmod-simp-compliance_markup` package before you
  upgrade.  Its release in SIMP 6.6.0 requires older versions of
  :pupmod:`simp/simplib` and :pupmod:`puppetlabs/stdlib` than this release
  ships, and the ``simp`` package does not remove it.

* In :file:`hiera.yaml`, add a hierarchy level that uses the new backend.  If
  the environment already has a ``compliance_markup::enforcement`` level,
  replace it:

  .. code-block:: yaml

     - name: SIMP Compliance Engine
       lookup_key: compliance_engine::enforcement

  The SIMP environment skeleton puts this level last, so that any data set
  above it overrides the profiles.

* Rename the Hiera keys that configure the backend:

  +----------------------------------------------------+----------------------------------------------+
  | simp/compliance_markup                             | simp/compliance_engine                       |
  +====================================================+==============================================+
  | ``compliance_markup::enforcement``                 | ``compliance_engine::enforcement``           |
  +----------------------------------------------------+----------------------------------------------+
  | ``compliance_markup::compliance_map``              | ``compliance_engine::compliance_map``        |
  +----------------------------------------------------+----------------------------------------------+
  | ``compliance_markup::enforcement_tolerance_level`` | ``compliance_engine::enforcement_tolerance`` |
  +----------------------------------------------------+----------------------------------------------+

  To keep reading the old keys while you move, set the
  ``compliance_markup_compatibility`` option on the hierarchy level.  The
  backend then merges the old keys with the new ones:

  .. code-block:: yaml

     - name: SIMP Compliance Engine
       lookup_key: compliance_engine::enforcement
       options:
         compliance_markup_compatibility: true

* Remove ``include compliance_markup``, and the ``$compliance_profile``
  variable, from :file:`site.pp`.  The :file:`site.pp` in earlier SIMP
  environment skeletons includes the class, which writes compliance
  reports.  :pupmod:`simp/compliance_engine` is only a
  Hiera backend: it has no class, and does not write compliance reports, so
  the ``compliance_markup`` class parameters, such as
  ``compliance_markup::report_types``, have no replacement.

When ``compliance_engine::enforcement`` lists more than one profile and two of
them set the same key, the first profile listed wins for scalar values.

Compliance profiles
~~~~~~~~~~~~~~~~~~~

The ``disa_stig`` and ``nist_800_53:rev4`` profiles, which
:pupmod:`simp/compliance_markup` and the SIMP modules shipped, have been
removed.  A profile name that no module defines is logged as an error and
ignored, so remove these names from ``compliance_engine::enforcement``.

* DISA STIG profiles for Red Hat Enterprise Linux 8, 9 and 10 and Oracle Linux
  8 and 9 are in the ``sicura/simp_enterprise_el_disa`` module
  (:package:`pupmod-sicura-simp_enterprise_el_disa`), which the
  :package:`simp-extras` package installs.  Its profiles are named after the STIG's mission
  assurance category (MAC) and confidentiality level, from
  ``disa:mac-1:classified`` to ``disa:mac-3:public``.
* There is no NIST 800-53 profile in this release.

.. _changelog-7.0.0-simp-defaults:

Reduced blast radius and the simp:defaults profile
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

In SIMP 6.6.0, including one of the modules below applied SIMP's settings to
the system: it replaced whole configuration files, managed services, and
purged directories, so that one ``include`` could change much more than the
person who wrote it intended.  To reduce that blast radius, these modules now
only install their packages when they are included without parameters:

+---------------------------+-----------------------------------------------+
| Module                    | Changed in                                    |
+===========================+===============================================+
| :pupmod:`simp/aide`       | 9.0.0                                         |
+---------------------------+-----------------------------------------------+
| :pupmod:`simp/auditd`     | 11.0.0                                        |
+---------------------------+-----------------------------------------------+
| :pupmod:`simp/dconf`      | 3.0.0                                         |
+---------------------------+-----------------------------------------------+
| :pupmod:`simp/libreswan`  | 5.0.0                                         |
+---------------------------+-----------------------------------------------+
| :pupmod:`simp/pupmod`     | 13.0.0                                        |
+---------------------------+-----------------------------------------------+
| :pupmod:`simp/rsyslog`    | 11.0.0                                        |
+---------------------------+-----------------------------------------------+
| :pupmod:`simp/simp`       | 10.0.0, for ``simp::kmod_blacklist``, and     |
|                           | 11.0.0, for ``simp::sysctl``.  Both now       |
|                           | manage nothing when included.                 |
+---------------------------+-----------------------------------------------+
| :pupmod:`simp/ssh`        | 9.0.0                                         |
+---------------------------+-----------------------------------------------+
| :pupmod:`simp/sssd`       | 11.0.0                                        |
+---------------------------+-----------------------------------------------+
| :pupmod:`simp/sudo`       | 7.0.0                                         |
+---------------------------+-----------------------------------------------+
| :pupmod:`simp/useradd`    | 4.0.0                                         |
+---------------------------+-----------------------------------------------+

Everything else they did is now controlled by parameters.  Most of those
parameters default to ``undef``, which leaves the setting alone, and many of
the modules now edit configuration files one setting at a time, instead of
replacing the whole file.

Each of these modules ships a ``simp:defaults`` compliance profile, which sets
the parameters to restore the module's previous behavior.  Enforce it with the
Compliance Engine (see :ref:`changelog-7.0.0-compliance-engine`):

.. code-block:: yaml

   compliance_engine::enforcement:
     - simp:defaults

The ``simp``, ``simp_lite`` and ``poss`` scenarios in the SIMP environment
skeleton enforce ``simp:defaults``, so new environments keep the SIMP
behavior.  To enforce a DISA STIG profile as well, list it before
``simp:defaults``, so that its settings win:

.. code-block:: yaml

   compliance_engine::enforcement:
     - disa:mac-1:classified
     - simp:defaults

.. IMPORTANT::

   Upgrading does not add ``simp:defaults`` to an existing environment.  Add
   the Compliance Engine level to its :file:`hiera.yaml` and enforce
   ``simp:defaults`` before you deploy these modules to it.  Otherwise, the
   modules stop managing most of what they managed before, and some of them
   remove files and settings that earlier releases wrote.  For example,
   :pupmod:`simp/simp` removes the ``prevent_core`` rule from
   :file:`/etc/security/limits.conf`, and no longer blacklists the kernel
   modules that the SCAP Security Guide lists.

``simp:defaults`` does not always reproduce the earlier behavior exactly.
Read the CHANGELOG of each module above for the details before you upgrade.

.. todo::

   Add simp/krb5 9.0.0 to the table if it is in the release.

.. todo::

   In simp/ssh and simp/libreswan, ``simp:defaults`` turns on the firewall
   rules regardless of ``simp_options::firewall`` until
   simp/pupmod-simp-ssh#267 and simp/pupmod-simp-libreswan#165 are released.
   Describe the result here, or remove this todo once they are.

.. _changelog-7.0.0-rngd:

rngd replaces haveged
^^^^^^^^^^^^^^^^^^^^^

:pupmod:`simp/haveged` has been removed from the release.  The new
:pupmod:`simp/rngd` module, which manages :program:`rngd` from the
:package:`rng-tools` package, replaces it.  Like the other refactored modules,
:pupmod:`simp/rngd` only installs the package when it is included without
parameters; set ``rngd::service_ensure`` and ``rngd::service_enable`` to run the
service.

Each module that could include :pupmod:`simp/haveged` has a new ``rngd``
parameter, and its ``haveged`` parameter is deprecated, to be removed in the
module's next major release:

* ``krb5::rngd``
* ``libreswan::rngd``
* ``postfix::server::rngd``
* ``pupmod::rngd``
* ``simp_apache::ssl::rngd``
* ``ssh::client::rngd`` and ``ssh::server::conf::rngd``
* ``stunnel::rngd`` and ``stunnel::instance::rngd``
* ``vsftpd::rngd``

The ``simp:defaults`` profiles of :pupmod:`simp/libreswan` and
:pupmod:`simp/ssh` use :program:`rngd`, and the SIMP environment skeleton's
scenarios set:

.. code-block:: yaml

   pupmod::rngd: true
   rngd::service_ensure: running
   rngd::service_enable: true

To move an existing environment:

* Remove the :package:`pupmod-simp-haveged` package before you upgrade.  Its
  last release requires older versions of :pupmod:`simp/simplib`,
  :pupmod:`puppetlabs/stdlib` and :pupmod:`puppet/systemd` than this release
  ships, so it is likely to block the upgrade, and the ``simp`` package does
  not remove it.
* Earlier SIMP environment skeletons set ``simp_options::haveged: true``.
  While it is set, the modules above, apart from :pupmod:`simp/ssh`, still
  include ``haveged`` unless their ``rngd`` parameter is ``true``.  The class
  is no longer installed, so catalogs fail to compile.  Replace the key with
  ``simp_options::haveged: false`` and the settings above.
* :pupmod:`simp/krb5` uses :program:`haveged` when ``simp_options::haveged``
  is not set at all.  Set ``krb5::rngd: true`` wherever you use
  :pupmod:`simp/krb5`, in new environments too.

Upgrading does not remove :program:`haveged` from systems where it was
installed.

.. _changelog-7.0.0-ntp-servers:

simp_options::ntpd::servers is now simp_options::ntp::servers
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:pupmod:`simp/ntpd` has been removed, because EL8 and later ship only
:program:`chronyd`.  :pupmod:`simp/simp_options` 3.0.0 removes the
``simp_options::ntpd`` class, so rename ``simp_options::ntpd::servers`` to
``simp_options::ntp::servers`` in your Hiera data.

:pupmod:`puppet/chrony` and the SIMP client kickstart read the new key.  If you
do not rename it, kickstarted clients skip their initial time sync, and clock
skew can then break certificate validation while they bootstrap.

.. _changelog-7.0.0-tcpwrappers:

TCP Wrappers and xinetd support has been removed
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

TCP Wrappers does not exist on EL8 or later, and EL9 and EL10 do not ship
:program:`xinetd`, so :pupmod:`simp/tcpwrappers` and :pupmod:`simp/xinetd` have
been removed, along with the parameters that used them.  Remove these keys from
your Hiera data:

* ``simp_options::tcpwrappers``
* ``nfs::tcpwrappers`` and ``nfs::manage_tcpwrappers``
* ``rsyslog::server::enable_tcpwrappers``
* ``simp_snmpd::tcpwrappers``
* ``ssh::server::conf::tcpwrappers``
* ``stunnel::connection::tcpwrappers`` and ``stunnel::instance::tcpwrappers``
* ``vsftpd::tcpwrappers``

:pupmod:`simp/vnc` 9.0.0 runs each VNC session from a systemd socket instead of
an :program:`xinetd` service, and no longer manages
:file:`/etc/xinetd.d/<name>`.  Remove those entries, and reload
:program:`xinetd`, before you upgrade, or the sockets cannot bind their ports.

.. _changelog-7.0.0-nm:

simp/network is replaced by simp/nm
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:pupmod:`simp/network` wrote :program:`ifcfg` files, which EL10 no longer
supports, and has been removed.  :pupmod:`simp/nm`, which manages
NetworkManager keyfiles, replaces it.  :pupmod:`simp/nm` is a copy of
``lsst/nm``, and keeps its ``nm`` class and ``nm::connection`` defined type,
so its interface is not the same as :pupmod:`simp/network`'s.  Move any
``network::*`` resources and Hiera data to ``nm::connection``.

.. todo::

   ``simp config`` in rubygem-simp-cli 8.0.0 still applies ``network::eth``
   when it sets up the network interface (simp/rubygem-simp-cli#223).  Say
   what to do if that is not fixed before the release.

.. _changelog-7.0.0-sudosh:

sudosh is no longer a supported logged shell
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:pupmod:`simp/sudosh` has been removed, and ``simp::admin::logged_shell`` no
longer accepts ``sudosh``.  :pupmod:`simp/tlog` is the only supported logged
shell.  Remove any ``simp::admin::logged_shell: sudosh`` setting from your
Hiera data.

The ``simp_options::clamav`` key has also been removed.  To manage ClamAV,
include the ``clamav`` class.

.. _changelog-7.0.0-firewall:

firewalld is the default firewall backend everywhere
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

SIMP 6.6.0 chose between :program:`firewalld` and :program:`iptables` for each
system by inspecting it.  In this release, the choice is a setting, and
:program:`firewalld` is the default:

* :pupmod:`simp/iptables` 9.0.0 selects its backend only from the new
  ``iptables::backend`` parameter, which is ``firewalld`` or ``iptables`` and
  defaults to ``firewalld``.  To keep a system on :program:`iptables`, set
  ``iptables::backend: iptables``.  ``iptables::use_firewalld`` still works,
  but is deprecated, and the ``iptables::use_firewalld()`` function has been
  removed.  In :program:`firewalld` mode, the module no longer installs
  :package:`iptables-services`, which EL10 does not ship.
* :pupmod:`simp/iptables` 10.0.0: ``iptables::enable`` defaults to ``true``,
  instead of following ``simp_options::firewall``.  If a system uses the
  :program:`iptables` backend, sets ``simp_options::firewall: false``, and
  still includes ``iptables``, set ``iptables::enable: false`` to keep the
  firewall off.
* :pupmod:`simp/simp_firewalld` 3.0.0: ``simp_firewalld::enable`` defaults to
  ``true``, instead of following the ``simplib__firewalls`` fact.  Set it to
  ``false`` where :program:`firewalld` must not be managed.
* :pupmod:`simp/simp_options` 3.2.0 sets ``simp_options::firewall: false`` in
  its module data, so modules that look the key up get ``false`` unless your
  Hiera data sets it.

The ``simp`` scenario in the SIMP environment skeleton sets
``simp_options::firewall: true``, and the ``simp_lite`` and ``poss`` scenarios
set it to ``false``.

.. _changelog-7.0.0-pxe:

PXE installs take FIPS mode and the kickstart from installer options
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

The SIMP kickstarts no longer turn on FIPS mode themselves.  The installer
does it, from the ``fips=1`` or ``fips=0`` option on its command line, and the
kickstarts stop the install when neither is given.

:pupmod:`simp/tftpboot` 9.0.0 changes the PXE boot entries to match:

* The ``fips`` parameter of ``tftpboot::linux_model`` and
  ``tftpboot::linux_model_efi`` defaults to ``simp_options::fips``, so on a
  SIMP server with ``simp_options::fips: true``, systems PXE booted from a model
  that does not set ``fips`` are installed in FIPS mode.  Set ``fips => false``
  on a model to keep the old behavior.
* The boot entries pass the kickstart location as ``inst.ks=`` instead of
  ``ks=``, which EL9 and EL10 ignore.  Add the ``inst.`` prefix to any other
  installer options in a model's ``extra`` parameter, such as ``repo=``,
  ``ksdevice=`` and ``stage2=``.  The module logs a warning when it finds one
  without the prefix.
* The ``legacy_grub`` parameter of ``tftpboot::linux_model_efi`` and
  ``tftpboot::assign_host_efi`` has been removed.

.. _changelog-7.0.0-module-changes:

Other module changes that need action
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

These changes are not covered by ``simp:defaults``.  Each module's CHANGELOG
has the full list of its changes.

:pupmod:`simp/cron` 2.0.0
  :file:`/etc/cron.deny` is no longer removed.  Set
  ``cron::cron_deny_ensure: absent`` to keep removing it.

:pupmod:`simp/nfs` 9.0.0
  Removes ``nfs::minimum_os_version``, ``nfs::manage_sysconfig_nfs``,
  ``nfs::custom_daemon_args``, ``nfs::apply_selinux_hotfix`` and the
  ``nfs::selinux_hotfix`` class.  Set daemon options in :file:`/etc/nfs.conf`
  with ``nfs::custom_nfs_conf_opts`` instead.

:pupmod:`simp/pupmod` 13.0.0
  ``pupmod::ca_server``, ``pupmod::ca_port``, ``pupmod::puppet_server`` and
  ``pupmod::master::ca_port`` still default to the ``simp_options::puppet::*``
  keys, but no longer fall back to ``$server``, ``8141`` and
  ``puppet.<domain>`` when those keys are not set.  If you do not set the
  ``simp_options::puppet::*`` keys, set these parameters.

:pupmod:`simp/rsyslog` 9.1.0 to 11.0.0
  * The UDP listener now binds to ``rsyslog::udp_listen_address``, which
    defaults to ``127.0.0.1``.  On a log server that receives syslog over UDP
    from other systems, set it, for example to ``0.0.0.0``.
  * ``rsyslog::enable_tls_logging`` defaults to ``undef``.  When it and a
    rule's ``use_tls`` are both unset, an existing forwarding rule keeps its
    TLS setting, and a new one forwards in plain text.  Set one of them
    wherever logs must be forwarded over TLS.
  * Rule files are named ``host_name`` instead of ``hostname``, because the
    EL10 SELinux policy stops :program:`rsyslog` from reading files with
    ``hostname`` in their names.
  * The module manages ``LimitNOFILE`` with a systemd drop-in instead of
    editing the packaged unit file.  Run ``rpm --restore rsyslog`` once on each
    upgraded system, to clear the changed-file warning on the unit file.

:pupmod:`simp/simp` 8.0.0
  ``simp::mail_server`` defaults to ``false``, so the SIMP scenarios no
  longer install Postfix on every system.  Set ``simp::mail_server: true`` to
  keep it.

:pupmod:`simp/simplib` 5.0.0 and 7.0.0
  * ``simplib::assert_metadata``, ``simplib::module_metadata::assert`` and
    ``simplib::assert_optional_dependency`` log a warning by default, instead
    of failing the catalog.  For example, a catalog for an OS that a module
    does not support now compiles.
  * ``Simplib::Hostname`` follows RFC 1123, so values such as ``1.2.3.400``
    fail to validate.
  * The ``Pattern`` data types, such as ``Simplib::Hostname``,
    ``Simplib::Domain`` and ``Simplib::URI``, match the whole string instead
    of one line, so multi-line values fail to validate.

:pupmod:`simp/ssh` 9.0.0 and 10.0.0
  * 9.0.0 removes ``ssh::server::conf::fips``,
    ``ssh::server::conf::enable_fallback_ciphers``,
    ``ssh::server::conf::fallback_ciphers`` and the ``ssh::server::params``
    class.  The ``simp:defaults`` profile sets the ciphers, MACs and key
    exchange algorithms, with separate values on FIPS systems.
  * On EL9 and later, 10.0.0 writes the server settings to
    :file:`/etc/ssh/sshd_config.d/00-simp.conf` instead of
    :file:`/etc/ssh/sshd_config`, so that drop-ins such as
    :file:`50-redhat.conf` no longer override them.  Use a crypto policy
    sub-policy to choose algorithms there.
  * On EL9 and later cloud images, ``simp:defaults`` sets
    ``PasswordAuthentication yes``, which overrides the ``no`` that
    :program:`cloud-init` writes.  Set
    ``ssh::server::conf::passwordauthentication: false`` to keep password
    authentication off.

:pupmod:`simp/sssd` 10.0.0 to 11.0.0
  * The LDAP provider's ``ldap_user_cert`` parameter is renamed
    ``ldap_user_certificate``.
  * On EL10, the module no longer writes the six options that SSSD 2.10
    removed: ``config_file_version``, ``reconnection_retries`` and
    ``enable_files_domain`` in ``[sssd]``, ``reconnection_retries`` in
    ``[nss]`` and ``[pam]``, and ``ssh_hash_known_hosts`` in ``[ssh]``.
    Remove them from your EL10 Hiera data.
  * ``sssd::domains`` is deprecated in favor of ``sssd::domains_entries``, and
    no longer lists ``LOCAL`` by default.  :program:`simp config` writes
    ``sssd::domains_entries``.

:pupmod:`simp/svckill` 5.2.2
  On Red Hat Enterprise Linux, the ``rhsm``, ``rhsm-facts`` and ``rhsmcertd``
  services are ignored by name, so a ``--^rhsm*`` knockout no longer applies.
  Use ``--rhsm``, ``--rhsm-facts`` and ``--rhsmcertd`` instead.

The selinux_login type moved to simp/vox_selinux
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:pupmod:`simp/selinux` 5.0.0 no longer ships a ``selinux_login`` type and
provider, and requires :pupmod:`simp/vox_selinux` 6.0.0 or later.
:pupmod:`simp/vox_selinux` 6.0.0 and later ship their own ``selinux_login``
type, with different properties, so earlier :pupmod:`simp/selinux` releases
cannot be used with them.

If you set ``simp::admin::set_selinux_login``, use the :pupmod:`simp/simp`
release that ships with this release.  Earlier :pupmod:`simp/simp` releases
declare the removed ``selinux_login`` type.

.. todo::

   Name the simp/simp release that declares vox_selinux::login.

If you declare ``selinux_login`` resources directly, declare
``vox_selinux::login`` instead:

.. code-block:: puppet

   vox_selinux::login { '%administrators':
     selinux_login_name => '%administrators',
     selinux_user       => 'staff_u',
     selinux_mlsrange   => 's0-s0:c0.c1023',
   }

``selinux::login_resources`` still works, and now declares
``vox_selinux::login`` for each entry:

* Use the ``selinux_user`` and ``selinux_mlsrange`` keys.  The old ``seuser``
  and ``mls_range`` keys still work, but log a deprecation warning.
* An entry that is not ``ensure: absent`` must set ``selinux_user`` (or the
  deprecated ``seuser``).  An entry that sets only an MLS range, to change an
  existing mapping, now fails to compile.
* If an entry sets both spellings of the same key, such as ``seuser`` and
  ``selinux_user``, the new key wins and the old one is ignored with a
  warning.  This can happen when different Hiera layers set the same login,
  because ``selinux::login_resources`` is deep merged.
* Write MLS ranges in their untranslated form, such as ``s0-s0:c0.c1023``.
  A translated name such as ``SystemLow-SystemHigh`` is reapplied on every
  run.
* An entry that does not set ``selinux_mlsrange`` gets the default MLS range
  of its SELinux user, and replaces the range of an existing mapping.
  Previously, the existing range was kept.

.. code-block:: yaml

   selinux::login_resources:
     '%administrators':
       selinux_user: staff_u
       selinux_mlsrange: s0-s0:c0.c1023

Declare each login in only one place.  A login that appears in both
``selinux::login_resources`` and a ``vox_selinux::login`` declaration fails to
compile with a duplicate declaration error.

simp/selinux fails if vox_selinux::mode or vox_selinux::type is set
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:pupmod:`simp/selinux` manages :file:`/etc/selinux/config` and the running
SELinux mode.  When ``vox_selinux::mode`` or ``vox_selinux::type`` is set,
:pupmod:`simp/vox_selinux` edits the same settings, and the two modules can
undo each other's changes.  :pupmod:`simp/selinux` 5.0.0 now fails to compile
when either is set, even to a value that matches its own.  The same applies to
``vox_selinux::config::mode`` and ``vox_selinux::config::type`` in Hiera.

Remove them from Hiera, and set the matching :pupmod:`simp/selinux` parameter
instead:

+--------------------------+------------------------+
| Remove                   | Set instead            |
+==========================+========================+
| ``vox_selinux::mode``    | ``selinux::ensure``    |
+--------------------------+------------------------+
| ``vox_selinux::type``    | ``selinux::mode``      |
+--------------------------+------------------------+

``selinux::mode`` accepts ``targeted`` and ``mls``.  The ``minimum`` policy
type that ``vox_selinux::type`` accepts has no equivalent.

Enabling SELinux on a disabled host boots in permissive mode first
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

A host that boots with SELinux disabled (``selinux=0`` on the kernel command
line, or ``SELINUX=disabled`` in :file:`/etc/selinux/config`) has an unlabeled
filesystem.  Earlier :pupmod:`simp/selinux` releases set such a host to boot
straight into enforcing mode, and with ``selinux::kernel_enforce`` the host
stopped early in boot, because systemd could not start.

When SELinux is disabled and ``selinux::ensure`` enables it,
:pupmod:`simp/selinux` 5.0.0 now:

#. sets the host to boot in permissive mode (``SELINUX=permissive``, and
   ``enforcing=0`` when ``selinux::kernel_enforce`` is set) and requests a
   relabel, whatever ``selinux::autorelabel`` is set to;
#. switches the host to enforcing on the first Puppet run after it boots with
   SELinux enabled.

Enabling SELinux therefore takes a reboot and another Puppet run before the
host enforces.

Facter reports SELinux disabled in most image builds and containers, so images
built with :pupmod:`simp/selinux` also get ``SELINUX=permissive`` and
:file:`/.autorelabel`.  If your image tooling labels the filesystem itself, set
``selinux::permissive_first_boot`` to ``false`` to write the target state
directly.

.. _changelog-7.0.0-deprecation-notices:

Deprecation Notices
-------------------

.. contents::
  :depth: 2
  :local:

simp/selinux and simp/vox_selinux will be replaced by puppet/selinux
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

A future major release of SIMP will remove :pupmod:`simp/selinux` and
:pupmod:`simp/vox_selinux`, and use :pupmod:`puppet/selinux` instead.
:pupmod:`simp/vox_selinux` is a renamed copy of :pupmod:`puppet/selinux`.
This deprecation does not require any changes for this release.

Some Hiera keys keep their names but change their meaning, so plan the move
from this table:

+------------------------------------------+----------------------------------+
| simp/selinux or simp/vox_selinux         | puppet/selinux                   |
+==========================================+==================================+
| ``selinux::ensure`` (``enforcing``,      | ``selinux::mode``                |
| ``permissive``, ``disabled``, or         |                                  |
| ``true``/``false``, which mean           |                                  |
| ``enforcing``/``disabled``)              |                                  |
+------------------------------------------+----------------------------------+
| ``selinux::mode`` (``targeted`` or       | ``selinux::type``                |
| ``mls``)                                 |                                  |
+------------------------------------------+----------------------------------+
| ``selinux::login_resources``             | ``selinux::login``               |
+------------------------------------------+----------------------------------+
| ``vox_selinux::<key>``                   | ``selinux::<key>``               |
+------------------------------------------+----------------------------------+

``selinux::login`` also takes entries of a different shape than
``selinux::login_resources``, so you cannot copy entries across unchanged:

* Each entry is keyed by a resource title, not by the login name, and must
  set ``selinux_login_name`` and ``selinux_user``.
* Every value must be a string, so the Boolean ``force`` key is rejected.
  :pupmod:`puppet/selinux` has no equivalent of the ``force`` guard on
  removing the ``__default__`` and ``root`` mappings, and does not request a
  relabel when they change.

The `retirement tracking issue`_ lists the :pupmod:`simp/selinux` features
that :pupmod:`puppet/selinux` does not have yet, and where each one will go.

.. _changelog-7.0.0-significant-updates:

Significant Updates
-------------------

.. todo::

   Add the significant updates.

.. _changelog-7.0.0-signing-key:

New package signing key
^^^^^^^^^^^^^^^^^^^^^^^

The packages in this release are signed with a new key,
``RPM-GPG-KEY-SIMP-7``, with SHA-512 signatures.  From this release on, each
SIMP major release has its own signing key.

* Key fingerprint: ``9009 9AA7 6586 505C D312  674A D5D4 4528 71FB 0046``

:package:`simp-gpgkeys` 4.0.2 and later ship it, and the
``simp::yum::repo::gpgkeys::simp()`` function in :pupmod:`simp/simp` 11.0.2 and
later lists it, so systems that use the SIMP server's repositories trust it.

:package:`simp-gpgkeys` 4.0.0 and later also:

* Add the OpenVox, EPEL 9 and EPEL 10 keys.
* Copy the OS release keys on AlmaLinux, Rocky Linux, Oracle Linux and CentOS
  Stream, as well as Red Hat Enterprise Linux and CentOS.
* Remove the expired ``RPM-GPG-KEY-SIMP-6`` and
  ``RPM-GPG-KEY-SICURA-CE-RELEASE`` keys.
* Remove the EL7-only CentOS 7 and EPEL 7 keys, so a SIMP server no longer
  serves them from :file:`/var/www/yum/SIMP/GPGKEYS`.

.. todo::

   Describe where the release packages are published, and how to set up the
   repositories (simp/simp-core#957).

.. _changelog-7.0.0-kickstarts:

Kickstarts and ISOs for EL8, EL9 and EL10
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

This release has new network kickstarts for EL8, EL9 and EL10.  The client
kickstart installs :package:`openvox-agent` and runs the SIMP client bootstrap,
and a new server kickstart installs :package:`openvox-server`, and the SIMP
packages when the yum server has a SIMP repository.  They detect Red Hat
Enterprise Linux, AlmaLinux, Rocky Linux, Oracle Linux and CentOS media.

The SIMP ISOs install OpenVox, and there is now an EL9 ISO alongside the EL8
one.

.. todo::

   Say whether there is an EL10 ISO (simp/rubygem-simp-rake-helpers#287).

:program:`unpack_dvd`, in :package:`simp-utils` 6.10.0, unpacks AlmaLinux,
Rocky Linux and Oracle Linux media, under the directories named after their
OS names (:file:`AlmaLinux`, :file:`Rocky` and :file:`OracleLinux`).  It reads
ISOs with :program:`xorriso`, and falls back to :program:`isoinfo`, which EL9
and later ship only in EPEL.

Security Announcements
----------------------

.. todo::

   Add the rest of the security announcements.

.. _changelog-7.0.0-rsync-anonymous:

rsync shares without users allowed anonymous access
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

In :pupmod:`simp/rsync` before 8.1.1, an ``rsync::server::section`` that set
only ``user_pass``, or set an empty ``auth_users``, became an anonymous share.
Clients of such a share must now send credentials, and a share with an empty
``auth_users`` rejects every connection.

SSH idle sessions were not closed
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

The ``simp:defaults`` profile of :pupmod:`simp/ssh` before 11.0.1 set
``ClientAliveCountMax`` to ``0``, which turns off idle-session termination, so
its 600-second ``ClientAliveInterval`` never closed a session.  It now sets
``ClientAliveCountMax`` to ``1``.

CVE-2016-2183 in FIPS mode
^^^^^^^^^^^^^^^^^^^^^^^^^^

:pupmod:`simp/simplib` 5.0.1 fixes :cve:`CVE-2016-2183` (SWEET32) in FIPS mode.

The ISO kickstarts no longer set published passwords
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

The kickstarts on earlier SIMP ISOs set the same password hashes on every
install: one for ``root``, one for the ``simp`` user, who is in the ``wheel``
group, and a GRUB password whose plain text is published.  Anyone at the
console could use the GRUB password to edit a boot entry and get a root shell.

In this release, the ISO kickstarts lock ``root``, and ask for the ``simp``
password and a GRUB password at the end of the install.

Earlier releases made you change the ``root`` and ``simp`` passwords at the
first login, but not the GRUB password.  If you installed from an earlier SIMP
ISO, set a new GRUB password on those systems.


.. _changelog-7.0.0-rpm-updates:

RPM Updates
-----------

OpenVox RPMs
^^^^^^^^^^^^

The OpenVox packages replace the Puppet packages:

+-----------------------------+-------------------------------+
| Puppet package              | OpenVox package               |
+=============================+===============================+
| :package:`puppet-agent`     | :package:`openvox-agent`      |
+-----------------------------+-------------------------------+
| :package:`puppetserver`     | :package:`openvox-server`     |
+-----------------------------+-------------------------------+
| :package:`puppetdb`         | :package:`openvoxdb`          |
+-----------------------------+-------------------------------+
| :package:`puppetdb-termini` | :package:`openvoxdb-termini`  |
+-----------------------------+-------------------------------+

.. todo::

   Add the OpenVox package versions this release was tested with, and the
   rest of the RPM updates.

Removed Puppet Modules
----------------------

The following modules were removed from the release, and have no replacement
in it.  Modules that were replaced are listed under
:ref:`changelog-7.0.0-replaced-modules`.

+---------------------------------+------------------------------------------------------------+
| Module                          | Notes                                                      |
+=================================+============================================================+
| :pupmod:`simp/chkrootkit`       |                                                            |
+---------------------------------+------------------------------------------------------------+
| :pupmod:`simp/hirs_provisioner` |                                                            |
+---------------------------------+------------------------------------------------------------+
| :pupmod:`simp/incron`           |                                                            |
+---------------------------------+------------------------------------------------------------+
| :pupmod:`simp/rkhunter`         |                                                            |
+---------------------------------+------------------------------------------------------------+
| ``simp/rsync_data_pre64``       |                                                            |
+---------------------------------+------------------------------------------------------------+
| :pupmod:`simp/simp_ipa`         |                                                            |
+---------------------------------+------------------------------------------------------------+
| :pupmod:`simp/tcpwrappers`      | See :ref:`changelog-7.0.0-tcpwrappers`                     |
+---------------------------------+------------------------------------------------------------+
| :pupmod:`simp/tpm`              | For TPM 1.2.  :pupmod:`simp/tpm2` is still in the release. |
+---------------------------------+------------------------------------------------------------+
| :pupmod:`simp/xinetd`           | See :ref:`changelog-7.0.0-tcpwrappers`                     |
+---------------------------------+------------------------------------------------------------+
| :pupmod:`puppetlabs/translate`  |                                                            |
+---------------------------------+------------------------------------------------------------+
| :pupmod:`treydock/kdump`        |                                                            |
+---------------------------------+------------------------------------------------------------+

.. _changelog-7.0.0-replaced-modules:

Replaced Puppet Modules
-----------------------

+------------------------------------+---------------------------------------------------------------------------------+
| Original                           | Replacement                                                                     |
+====================================+=================================================================================+
| :pupmod:`simp/compliance_markup`   | :pupmod:`simp/compliance_engine` (see :ref:`changelog-7.0.0-compliance-engine`) |
+------------------------------------+---------------------------------------------------------------------------------+
| :pupmod:`simp/haveged`             | :pupmod:`simp/rngd` (see :ref:`changelog-7.0.0-rngd`)                           |
+------------------------------------+---------------------------------------------------------------------------------+
| :pupmod:`simp/network`             | :pupmod:`simp/nm` (see :ref:`changelog-7.0.0-nm`)                               |
+------------------------------------+---------------------------------------------------------------------------------+
| :pupmod:`simp/ntpd`                | :pupmod:`puppet/chrony` (see :ref:`changelog-7.0.0-ntp-servers`)                |
+------------------------------------+---------------------------------------------------------------------------------+
| :pupmod:`simp/simp_openldap`       | :pupmod:`simp/simp_ds389`                                                       |
+------------------------------------+---------------------------------------------------------------------------------+
| :pupmod:`simp/sudosh`              | :pupmod:`simp/tlog` (see :ref:`changelog-7.0.0-sudosh`)                         |
+------------------------------------+---------------------------------------------------------------------------------+
| ``herculesteam/augeasproviders_*`` | ``puppet/augeasproviders_*``                                                    |
+------------------------------------+---------------------------------------------------------------------------------+
| :pupmod:`onyxpoint/gpasswd`        | :pupmod:`simp/gpasswd`                                                          |
+------------------------------------+---------------------------------------------------------------------------------+
| :pupmod:`trlinkin/nsswitch`        | :pupmod:`puppet/nsswitch`                                                       |
+------------------------------------+---------------------------------------------------------------------------------+

.. _changelog-7.0.0-fixed-bugs:

Fixed Bugs
----------

.. contents::
  :depth: 2
  :local:

.. todo::

   List the rest of the fixed bugs.

pupmod-simp-auditd
^^^^^^^^^^^^^^^^^^

* Changed audit rules are loaded when the kernel is already enforcing
  auditing.  Since 9.0.0, ``auditd::warn_if_reboot_required`` replaced loading
  them, so a changed rule took effect only after the next reboot (11.3.1).

pupmod-simp-clamav
^^^^^^^^^^^^^^^^^^

* ``clamav::enable_freshclam`` installs :package:`clamav-freshclam` and runs
  its service.  The daily cron job called a :program:`freshclam` program that
  the :package:`clamav` package does not ship, so the virus signatures were
  never updated (7.2.0).

pupmod-simp-rsync
^^^^^^^^^^^^^^^^^

* See :ref:`changelog-7.0.0-rsync-anonymous` (8.1.1).

pupmod-simp-sssd
^^^^^^^^^^^^^^^^

* On EL10, where the SSSD back end runs as the ``sssd`` user, StartTLS to the
  LDAP server failed, because that user could not read the copied private
  key.  The new ``sssd::app_pki_group`` parameter sets the key's group, and
  defaults to ``sssd`` on EL10 (10.2.0).

New Features
------------

.. todo::

   List the new features.

Known Bugs and Limitations
--------------------------

.. todo::

   List the known bugs and limitations.

ISO installs cannot run unattended
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

The ISO kickstarts ask for the ``simp`` password and the GRUB password at the
end of the install, so an ISO install needs someone at the console.

simp/pupmod's OpenVox release package defaults to OpenVox 8
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

``pupmod::master::install::version`` defaults to ``8``.  If you set
``pupmod::master::install::install_release_package: true`` on a server that
runs OpenVox 9, also set ``pupmod::master::install::version: 9``.  Otherwise,
:pupmod:`simp/pupmod` adds the OpenVox 8 repository next to the OpenVox 9
one.

.. _Upgrading from Puppet 7 to Puppet 8: https://www.puppet.com/docs/puppet/8/upgrading-from-puppet7.html
.. _retirement tracking issue: https://github.com/simp/pupmod-simp-selinux/issues/170
