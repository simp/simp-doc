.. _SIMP Compliance Engine:

The SIMP Compliance Engine
--------------------------

The :term:`SIMP Compliance Engine` applies :term:`SIMP compliance profiles
<SIMP compliance profile>` to your nodes. A profile is a named set of values
for Puppet :term:`class` parameters. When you enforce a profile, its values
reach the classes through :term:`automatic parameter lookup`.

The :pupmod:`simp/compliance_engine` Puppet module provides this capability. It
is a :term:`Hiera backend`, so you enable it in :file:`hiera.yaml` and do not
include a class.

.. NOTE::

   The Compliance Engine only enforces profiles. It does not create the
   compliance reports that the ``compliance_markup`` module created in earlier
   SIMP releases.

Enabling the SIMP Compliance Engine
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

New SIMP environments already have the Compliance Engine enabled. To enable it
in an environment that you created before SIMP 7.0.0, follow
:ref:`upgrade-7.0.0-compliance-engine`. The order of those steps matters.

The Compliance Engine is the last level of the ``hierarchy`` in the
environment's :file:`hiera.yaml`:

.. code-block:: yaml

   ---
   version: 5
   defaults:
     datadir: data
     data_hash: yaml_data

   hierarchy:
     # Data at these levels overrides the enforced profiles
     - name: Per-node data
       paths:
         - "hosts/%{trusted.certname}.yaml"

     - name: General data
       paths:
         - "common.yaml"

     # Keep this level last
     - name: SIMP Compliance Engine
       lookup_key: compliance_engine::enforcement

This example is shortened. The :file:`hiera.yaml` in a SIMP environment has
more levels.

:term:`Hiera` searches the levels from top to bottom. With the Compliance Engine
last, a value that you set in your own Hiera data overrides the value from a
profile. See the `Hiera config file syntax`_ page for more information.

The ``simp:defaults`` Profile
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Many SIMP modules only install their packages unless you enforce the
``simp:defaults`` profile. This profile holds the settings that SIMP applies to
a system by default.

The ``simp``, ``simp_lite`` and ``poss`` scenarios enforce ``simp:defaults``.
The ``remote_access`` scenario does not enforce a profile.

Discovering Available Profiles
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Each module can carry profile data in its
:file:`SIMP/compliance_profiles` directory. SIMP |simp_version| has these
profiles for Linux:

* ``simp:defaults``
* ``disa:mac-1:classified``, ``disa:mac-1:sensitive``, ``disa:mac-1:public``
* ``disa:mac-2:classified``, ``disa:mac-2:sensitive``, ``disa:mac-2:public``
* ``disa:mac-3:classified``, ``disa:mac-3:sensitive``, ``disa:mac-3:public``

The ``disa`` profiles apply :term:`DISA STIG` settings. Choose the one that
matches your system's Mission Assurance Category (MAC) level and
classification. They have settings for RHEL 8, 9 and 10, and for Oracle Linux 8
and 9. On any other OS, they change nothing.

The ``disa`` profiles are in the
:github:`simp/pupmod-sicura-simp_enterprise_el_disa` module, which the
:package:`simp-extras` package installs on the SIMP server. The module must also
be in your environment's :file:`modules` directory. See
:ref:`howto-generate-a-simp-puppetfile`.

To list the profiles in the ``production`` environment, run this on the SIMP
server:

.. code-block:: bash

   /opt/puppetlabs/puppet/bin/ruby \
     -I /etc/puppetlabs/code/environments/production/modules/compliance_engine/lib \
     -r compliance_engine \
     -e 'data = ComplianceEngine::Data.new' \
     -e 'data.open_environment("/etc/puppetlabs/code/environments/production/modules")' \
     -e 'puts data.profiles.keys.sort'

The list can include a profile that has no settings for your OS.

Profile Enforcement
^^^^^^^^^^^^^^^^^^^

Set ``compliance_engine::enforcement`` in Hiera to the list of profiles that
you want to enforce. For example, to enforce a ``disa`` profile on one node, add
this to the node's file in :file:`data/hosts`:

.. code-block:: yaml

   ---
   compliance_engine::enforcement:
     - disa:mac-1:classified

In the scenarios that enforce ``simp:defaults``, Hiera adds your list in front
of the scenario's list. This node enforces ``disa:mac-1:classified`` and then
``simp:defaults``, so you do not need to repeat ``simp:defaults``.

When two profiles set different values for the same parameter, the profile that
comes first in the list wins. Lists and hashes are combined.

The settings apply the next time Puppet runs on the node. To turn on STIG
settings without losing access to the node, follow
:ref:`howto-enable-stig-mode`.

.. _Hiera config file syntax: https://docs.openvoxproject.org/openvox/latest/hiera_config_yaml_5.html
