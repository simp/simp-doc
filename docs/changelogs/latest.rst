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

:pupmod:`simp/selinux` no longer ships a ``selinux_login`` type and provider.
:pupmod:`simp/vox_selinux` 6.x ships its own ``selinux_login`` type, with
different properties, and the two cannot be installed together.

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
* An entry that is not ``ensure: absent`` must set ``selinux_user``.
* Write MLS ranges in their untranslated form, such as ``s0-s0:c0.c1023``.
  A translated name such as ``SystemLow-SystemHigh`` is reapplied on every
  run.
* When you change an existing mapping and do not set ``selinux_mlsrange``,
  the MLS range is reset to the default range of the SELinux user.
  Previously, the existing range was kept.

.. code-block:: yaml

   selinux::login_resources:
     '%administrators':
       selinux_user: staff_u
       selinux_mlsrange: s0-s0:c0.c1023

Declare each login in only one place.  A login that appears in both
``selinux::login_resources`` and a ``vox_selinux::login`` declaration fails to
compile with a duplicate declaration error.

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
You do not need to change anything for this release.

Some Hiera keys keep their names but change their meaning, so plan the move
from this table:

+------------------------------------------+----------------------------------+
| simp/selinux or simp/vox_selinux         | puppet/selinux                   |
+==========================================+==================================+
| ``selinux::ensure`` (``enforcing``,      | ``selinux::mode``                |
| ``permissive`` or ``disabled``)          |                                  |
+------------------------------------------+----------------------------------+
| ``selinux::mode`` (``targeted`` or       | ``selinux::type``                |
| ``mls``)                                 |                                  |
+------------------------------------------+----------------------------------+
| ``selinux::login_resources``             | ``selinux::login``               |
+------------------------------------------+----------------------------------+
| ``vox_selinux::<key>``                   | ``selinux::<key>``               |
+------------------------------------------+----------------------------------+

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
