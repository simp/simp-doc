.. _upgrade-6.6.0-to-7.0.0:

Upgrading from SIMP-6.6.0 to SIMP-7.0.0
---------------------------------------

.. contents:: :local:
   :depth: 3

.. _upgrade-7.0.0-openvox:

Replace Puppet with OpenVox on the SIMP Server
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

SIMP 7.0.0 uses OpenVox 9 instead of Puppet. On an EL8 SIMP server, the normal
package update replaces ``puppet-agent`` with ``openvox-agent`` and
``puppetserver`` with ``openvox-server``. Your configuration files and
certificates are kept. The service is still named ``puppetserver``.

.. IMPORTANT::

   Removing the old ``puppetserver`` package stops and disables the
   ``puppetserver`` service. No node can get a catalog until you start it again.

Run these steps as ``root`` on the SIMP server.

#. Back up the Puppet configuration and certificates:

   .. code-block:: sh

      cp -a /etc/puppetlabs /root/puppetlabs-6.6.0

#. Check your environments before you update. OpenVox 9 rejects some code that
   Puppet 6 and 7 accept, such as code that reads an unknown variable. This
   affects every node as soon as the new server starts. See
   :ref:`changelog-7.0.0-openvox` for the full list of changes.

   Run this for each environment, with its name in place of ``production``:

   .. code-block:: sh

      puppet lookup --compile --environment production \
        --strict=error --strict_variables simp_options::puppet::server

   It should print the name of your Puppet server. If it prints an ``Evaluation
   Error`` or ``Could not parse``, fix the code that it names.

   This only checks the code that the SIMP server itself uses. To check the code
   for your other nodes, turn on the same settings on the old server:

   .. code-block:: sh

      puppet config set strict error --section main
      puppet config set strict_variables true --section main
      systemctl restart puppetserver

   Let every node run Puppet, and fix any errors. These settings are the
   defaults in OpenVox 9, so you can leave them on. To turn them off again:

   .. code-block:: sh

      puppet config delete strict --section main
      puppet config delete strict_variables --section main
      systemctl restart puppetserver

#. Turn off the nightly package update. By default, SIMP 6.6.0 updates all
   packages on each node every night. Once the OpenVox packages are in a node's
   repositories, that would replace Puppet before the node's environment is
   ready. Add this to the Hiera data of every environment, then let every node
   run Puppet:

   .. code-block:: yaml

      simp::yum::schedule::enable: false

#. If your server gets its packages from online repositories and not from a SIMP
   ISO, add the OpenVox repository. See *Install The OpenVox Repository* in
   :ref:`gsg-installing_simp_from_a_repository`.

#. Follow the :ref:`ug-general-upgrade-instructions` up to and including the
   step that installs the RPMs. Leave the Puppet agent disabled.

#. Check that the OpenVox packages are installed:

   .. code-block:: sh

      rpm -q openvox-agent openvox-server

   If either one is not installed, stop here. None of the server's repositories
   has the OpenVox packages. Check the list with ``dnf repolist``, add the
   missing repository, and run ``yum update -y`` again.

#. Enable and start the server:

   .. code-block:: sh

      systemctl enable --now puppetserver

#. Check that the server still has your certificates:

   .. code-block:: sh

      puppetserver ca list --all

#. Find the new default configuration files:

   .. code-block:: sh

      find /etc/puppetlabs /etc/sysconfig -name '*.rpmnew'

   Each one is saved next to the file that it would have replaced. Compare the
   two, and keep your own file unless you need a setting from the new one.

#. Continue with the :ref:`ug-general-upgrade-instructions`, but stop before the
   step that re-enables Puppet. The SIMP server is now an OpenVox 9 agent, and
   its catalog does not compile in an environment from SIMP 6.6.0.

#. In the environment that you just updated, do all the steps in
   :ref:`upgrade-7.0.0-compliance-engine` and
   :ref:`upgrade-7.0.0-legacy-facts`.

#. Assign the SIMP server to the updated environment. If you use SIMP's node
   classifier, see :ref:`howto-simp-enc`.

#. Do the last step of the :ref:`ug-general-upgrade-instructions`, which
   re-enables Puppet.

#. Update your other nodes in the same order. On each one, disable Puppet and
   stop its timer, update the packages, assign the node to the updated
   environment, then re-enable Puppet and the timer. The commands are the same
   as on the SIMP server. When all nodes are done, remove the
   ``simp::yum::schedule::enable`` setting.

.. _upgrade-7.0.0-compliance-engine:

Enable the Compliance Engine in Existing Environments
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

In SIMP 7.0.0, many SIMP modules only install their packages unless the
``simp:defaults`` compliance profile is enforced. New environments enforce
it. Existing environments do not, so they stop applying SIMP settings after
the upgrade until you make the changes below.

.. IMPORTANT::

   * Use an environment that no node is assigned to, and move nodes to it only
     after the last step passes and you have done
     :ref:`upgrade-7.0.0-legacy-facts`. A node that runs Puppet partway through
     loses its SIMP settings.
   * Do these steps in order. If :file:`hiera.yaml` uses the Compliance Engine
     before the ``compliance_engine`` module is installed, every Hiera lookup
     in the environment fails.

These steps use an environment named ``test``. If you use a control repository,
make the changes on the branch for that environment and deploy it, because
:term:`r10k` overwrites changes made directly to the deployed files.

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

#. Remove the settings for two modules that SIMP 7.0.0 no longer includes.
   Catalogs fail to compile until you do.

   * ``compliance_markup``: in the environment's :file:`manifests/site.pp`,
     delete ``include compliance_markup`` and the line that sets
     ``$compliance_profile``.
   * ``haveged``, replaced by ``rngd``: wherever your Hiera data sets
     ``simp_options::haveged: true``, replace that line with the lines below.
     Check the scenario file and the files in :file:`data/hosts`.

   .. code-block:: yaml

      pupmod::rngd: true
      rngd::service_ensure: running
      rngd::service_enable: true

#. Add this to the end of the ``hierarchy`` in the environment's
   :file:`hiera.yaml`:

   .. code-block:: yaml

        - name: SIMP Compliance Engine
          lookup_key: compliance_engine::enforcement

   It must be last, so that your own Hiera data still overrides the profile.
   If you have a ``compliance_markup::enforcement`` level, remove it.

#. Add this to the environment's :file:`data/scenarios/<scenario>.yaml`, where
   ``<scenario>`` is your ``simp_scenario`` (``simp``, ``simp_lite`` or
   ``poss``):

   .. code-block:: yaml

      lookup_options:
        compliance_engine::enforcement:
          merge: unique

      compliance_engine::enforcement:
        - simp:defaults

   The ``lookup_options`` entry keeps ``simp:defaults`` enforced on hosts that
   list other profiles in their own Hiera data.

#. If your Hiera data sets ``compliance_markup::enforcement``, rename the key to
   ``compliance_engine::enforcement``. The Compliance Engine ignores the old
   key, so those profiles are no longer enforced until you do.

   Replace ``disa_stig`` with the profile for your system's MAC level and
   classification:

   * ``disa:mac-1:classified``, ``disa:mac-1:sensitive``, ``disa:mac-1:public``
   * ``disa:mac-2:classified``, ``disa:mac-2:sensitive``, ``disa:mac-2:public``
   * ``disa:mac-3:classified``, ``disa:mac-3:sensitive``, ``disa:mac-3:public``

   These profiles only have settings for RHEL and Oracle Linux.

   For example:

   .. code-block:: yaml

      compliance_engine::enforcement:
        - disa:mac-1:classified

   If you set it in the same file as ``simp:defaults``, use one list with
   ``simp:defaults`` last. The first profile in the list wins.

#. On the SIMP server, check that Hiera now returns a value from
   ``simp:defaults``. This one tells SIMP to start ``auditd`` at boot:

   .. code-block:: sh

      puppet lookup --compile --environment test auditd::service_enable

   It should print ``true``.

.. _upgrade-7.0.0-legacy-facts:

Replace Legacy Facts in Existing Environments
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

By default, OpenVox 9 agents do not send older fact names, such as ``fqdn``,
``hostname`` and ``domain``, to the server. The :file:`hiera.yaml` from SIMP
6.6.0 uses them, so Hiera skips these files without an error:

* :file:`data/domains/<domain>.yaml`
* :file:`data/hosts/<short hostname>.yaml`
* the :file:`.eyaml` versions of both

Files named for the node's certificate name, which is normally its full
hostname, still work.

#. In the environment's :file:`hiera.yaml`, replace each old name with the new
   one:

   ==================  =============================
   Old name            New name
   ==================  =============================
   ``facts.fqdn``      ``facts.networking.fqdn``
   ``facts.hostname``  ``facts.networking.hostname``
   ``facts.domain``    ``facts.networking.domain``
   ==================  =============================

#. Make the same change in your own Hiera data and manifests. In Puppet code,
   ``$facts['fqdn']``, ``$facts.get('fqdn')``, ``$fqdn`` and ``$::fqdn`` all
   become ``$facts['networking']['fqdn']``.

   Check :file:`manifests/site.pp` first. If it sets ``$hostgroup`` from
   ``$facts['fqdn']``, every node gets the ``default`` hostgroup until you
   change it.

#. Look for any that are left:

   .. code-block:: sh

      cd /etc/puppetlabs/code/environments/test
      grep -rnE '(facts\.(get\(.)?|facts\[.|\$\{?(::)?|%\{(::)?)(fqdn|hostname|domain)\b' \
        hiera.yaml data manifests

   It should print nothing, except variables with these names that your own code
   sets. Other older names, such as ``ipaddress`` and ``osfamily``, need
   replacing too. ``facter --show-legacy`` lists them along with the current
   names.

#. Compare your :file:`hiera.yaml` with the one in the SIMP 7.0.0
   :package:`simp-environment-skeleton` package:

   .. code-block:: sh

      diff /usr/share/simp/environment-skeleton/puppet/hiera.yaml \
        /etc/puppetlabs/code/environments/test/hiera.yaml

   Apart from comments, it should show only changes your site made. Do not copy
   the new file over yours, because that removes those changes.

   If the package is not installed, compare with `hiera.yaml in version 8.1.0`_
   of the skeleton.

.. _hiera.yaml in version 8.1.0: https://github.com/simp/simp-environment-skeleton/blob/8.1.0/environments/puppet/hiera.yaml
