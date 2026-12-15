.. _upgrade-6.6.0-to-7.0.0:

Upgrading from SIMP-6.6.0 to SIMP-7.0.0
---------------------------------------

.. contents:: :local:
   :depth: 3

.. _upgrade-7.0.0-compliance-engine:

Enable the Compliance Engine in Existing Environments
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

In SIMP 7.0.0, many SIMP modules only install their packages when they are
included. The settings they used to apply now come from the ``simp:defaults``
compliance profile, which the Compliance Engine enforces through Hiera.

New environments get this from ``simp-environment-skeleton`` 8.0.0. Existing
environments do not: the skeleton only seeds new ones. Until you make the
changes below, an existing environment that picks up the SIMP 7.0.0 modules
stops applying most of the SIMP configuration, without any error.

.. IMPORTANT::

   Make these changes in the order given. If :file:`hiera.yaml` names the
   ``compliance_engine::enforcement`` backend and the ``compliance_engine``
   module is not in the environment, every Hiera lookup in that environment
   fails, not only the compliance ones.

The steps below use an environment named ``test``. Replace ``test`` with the
name of your environment.

Add the compliance_engine Module
""""""""""""""""""""""""""""""""

The ``simp`` RPM requires ``pupmod-simp-compliance_engine``, so upgrading the
SIMP server installs it. Deploy it into the environment with the rest of the
modules:

* **Local deployment scenario:** follow
  :ref:`ug-incremental-upgrades-w-iso`. :command:`simp puppetfile generate`
  adds ``simp-compliance_engine`` to :file:`Puppetfile.simp`.
* **Control repositories:** add the module to the environment's
  :file:`Puppetfile`, at the version that SIMP 7.0.0 ships:

  .. code-block:: ruby

     mod 'simp-compliance_engine',
       :git => 'https://github.com/simp/rubygem-simp-compliance_engine',
       :tag => '2.0.0'

Check that the module is in place before you go on:

.. code-block:: sh

   ls /etc/puppetlabs/code/environments/test/modules/compliance_engine/metadata.json

Add the Compliance Engine Level to hiera.yaml
"""""""""""""""""""""""""""""""""""""""""""""

Add this level at the bottom of the ``hierarchy`` in
:file:`/etc/puppetlabs/code/environments/test/hiera.yaml`:

.. code-block:: yaml

     - name: SIMP Compliance Engine
       lookup_key: compliance_engine::enforcement

It must be the last level. Hiera stops at the first level that has a value,
so every level above it, including your site data in :file:`default.yaml`,
:file:`common.yaml` and per-host files, still overrides the profile.

If you already added a ``compliance_markup::enforcement`` level for the SIMP
6 Compliance Engine, replace it with this one. SIMP 7.0.0 replaces the
``compliance_markup`` module with ``compliance_engine``.

Enforce the simp:defaults Profile
"""""""""""""""""""""""""""""""""

Set ``compliance_engine::enforcement`` in your scenario's data file,
:file:`data/scenarios/<scenario>.yaml`, where ``<scenario>`` is the value of
``simp_scenario`` (``simp``, ``simp_lite`` or ``poss``):

.. code-block:: yaml

   compliance_engine::enforcement:
     - simp:defaults

This matches what the 8.0.0 skeleton writes for those scenarios. The
``remote_access`` scenario does not enforce it.

To enforce another profile as well, such as a DISA STIG profile, list it
before ``simp:defaults``. For a value that both profiles set, the first
profile in the list wins. Setting ``compliance_engine::enforcement`` at a
higher Hiera level replaces this list rather than adding to it.

Check the Result
""""""""""""""""

On the SIMP server, look up a parameter that ``simp:defaults`` sets:

.. code-block:: sh

   puppet lookup --environment test pupmod::master::base::helper_scripts

It should print ``true``. If it prints nothing, check the order of the steps
above, then run :command:`puppet lookup` with ``--explain`` to see which
Hiera levels were read.
