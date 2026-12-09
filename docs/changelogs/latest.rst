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


OS compatibility
----------------

.. todo::

   List the OS releases this release is known to work with.

.. _changelog-7.0.0-breaking-changes:

Breaking Changes
----------------

.. contents::
  :depth: 2
  :local:

.. todo::

   Add the remaining breaking changes.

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

Security Announcements
----------------------

.. todo::

   Add the security announcements.

RPM Updates
-----------

.. todo::

   Add the RPM updates.

Removed Puppet Modules
----------------------

.. todo::

   List the removed modules.

Replaced Puppet Modules
-----------------------

.. todo::

   List the replaced modules and their replacements.

.. _changelog-7.0.0-fixed-bugs:

Fixed Bugs
----------

.. todo::

   List the fixed bugs.

New Features
------------

.. todo::

   List the new features.

Known Bugs and Limitations
--------------------------

.. todo::

   List the known bugs and limitations.

.. _retirement tracking issue: https://github.com/simp/pupmod-simp-selinux/issues/170
