.. _upgrade-6.6.0-to-7.0.0:

Upgrading from SIMP-6.6.0 to SIMP-7.0.0
---------------------------------------

.. contents:: :local:
   :depth: 3

.. _upgrade-7.0.0-compliance-engine:

Enable the Compliance Engine in Existing Environments
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

In SIMP 7.0.0, many SIMP modules only install their packages unless the
``simp:defaults`` compliance profile is enforced. New environments enforce
it. Existing environments do not, so they stop applying SIMP settings after
the upgrade until you make the changes below.

.. IMPORTANT::

   Do these steps in order. If :file:`hiera.yaml` uses the Compliance Engine
   before the ``compliance_engine`` module is installed, every Hiera lookup
   in the environment fails.

These steps use an environment named ``test``.

#. Deploy the modules as usual. The ``compliance_engine`` module is included
   with SIMP 7.0.0. If you use a control repository, add it to your
   :file:`Puppetfile`:

   .. code-block:: ruby

      mod 'simp-compliance_engine',
        :git => 'https://github.com/simp/rubygem-simp-compliance_engine',
        :tag => '2.0.0'

   Check that it is installed:

   .. code-block:: sh

      ls /etc/puppetlabs/code/environments/test/modules/compliance_engine

#. Add this to the end of the ``hierarchy`` in
   :file:`/etc/puppetlabs/code/environments/test/hiera.yaml`:

   .. code-block:: yaml

        - name: SIMP Compliance Engine
          lookup_key: compliance_engine::enforcement

   It must be last, so that your own Hiera data still overrides the profile.
   If you have a ``compliance_markup::enforcement`` level, replace it with
   this one.

#. Add this to :file:`data/scenarios/<scenario>.yaml`, where ``<scenario>``
   is your ``simp_scenario`` (``simp``, ``simp_lite`` or ``poss``):

   .. code-block:: yaml

      compliance_engine::enforcement:
        - simp:defaults

#. Check that it worked:

   .. code-block:: sh

      puppet lookup --environment test pupmod::master::base::helper_scripts

   It should print ``true``.
