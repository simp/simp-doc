.. _ug-initial_server_configuration:

Initial SIMP Server Configuration
=================================

Introduction to the SIMP Utility
--------------------------------

The ``simp`` command provides a CLI intended to make the
configuration of the :term:`SIMP server` straightforward and repeatable.
In these instructions, we will be using the ``config`` and ``bootstrap``
options of the ``simp`` command

For a list of the commands ``simp`` provides, type :command:`simp help`. Type
:command:`simp <Command> --help` for more information on a specific command.

* :command:`simp config` sets up configuration required to bootstrap the SIMP server
  with Puppet.  It asks questions, generates configuration files, and applies
  preliminary server configuration based on the answers.  It records the options
  chosen in a file, :file:`/root/.simp/simp_conf.yaml` and generates a log file
  under :file:`/root/.simp/`.

  * You can use the ``--dry-run`` option to step through the questions without
    changing anything and then run :command:`simp config  -a /root/.simp/simp_conf.yaml`
    to apply the changes.

  * :command:`simp config` uses the ``production`` :term:`Puppet Environment` by
    default. If you want to use a different initial environment, see
    :ref:`howto-use-an-alternate-simp-config-environment`.

* :command:`simp bootstrap` uses several targeted Puppet runs to configure the rest
  of the system and generates a log file under :file:`/root/.simp/`.

For more details about initial configuration provided by :command:`simp
config`, see :ref:`gsg-advanced-configuration`.

Configuring the SIMP Server
---------------------------

.. WARNING::

   Puppet has problems when hostnames contain capital letters — do not use them!

#. Log on as a user that can gain ``root`` access and ``sudo`` to ``root``.

   * **If you installed from the ISO**

     * Log in as ``simp``.
     * Run  :command:`sudo su - root`.

   * **If you installed from RPM**

     * Create a local user that can escalate to ``root`` and use it to access the ``root`` account.

#. Run :command:`simp config` and configure the system as prompted.

   * These settings will be used to set up files appropriate for bootstrapping the system.

     * For each setting:

       * Press *Enter* to keep the recommended value or enter your desired value.

   * Check these recommended values before you accept them:

     * **Hostname** (``cli::network::hostname``): enter the server's real
       :term:`FQDN`. An ISO install sets the temporary name
       ``puppet.change.me``, and :command:`simp config` can recommend it. If
       you accept it, the server's Puppet certificates are created for that
       name.
     * **Whether to configure the network interface**
       (``cli::network::set_up_nic``): the recommended value is ``yes``.

       * ``yes`` configures the interface and resets it, which can drop an SSH
         session that uses it. The next question asks for ``static`` or
         ``dhcp``, and recommends ``static``. To use DHCP, enter ``dhcp``.
       * ``no`` leaves the interface as it is. :command:`simp config` still
         asks for the hostname and the address settings, and still sets the
         hostname.

     * **IP address, netmask, gateway and DNS servers**: the recommended values
       come from the running system. Make sure that they are the ones the
       server will keep.

   * For more details about :command:`simp config`'s installation variables
     and actions, see :ref:`gsg-advanced-configuration`.

   .. NOTE::

      If you see a message about 'simp bootstrap' being 'locked', follow the
      steps in :ref:`ug-prevent-lockout`:

   .. NOTE::

      If :command:`simp config` stops with an error, fix the problem it reports
      and run the same :command:`simp config` command again. It finds the
      answers it saved and lets you resume the session, without
      ``--force-config``. If it finishes but reports an action as ``failed``,
      there is no session to resume. See :ref:`ug-simp-config-recovery`.

.. _ug-initial_server_configuration-run_bootstrap:

3. Run :command:`simp bootstrap`.

   If your SIMP server is on a virtual machine, or slow system, the default timeout for the
   Puppet server to start (5 minutes) may be too short.  You will want to extend this time by using
   the ``-w`` option.

   For example, to extend the timeout to 10 minutes:

   .. code:: bash

      simp bootstrap -w 10

   .. NOTE::

      The length of the progress bars is not a reliable sign of a problem. Once
      the system has converged, Puppet runs make few changes, so their bars look
      alike.

      :command:`simp bootstrap` logs the output of its Puppet runs to
      :file:`/root/.simp/simp_bootstrap.log.{timestamp}`. The log has the
      errors from the standard runs only: the first, tagged runs
      (``--tags pupmod,simp``) discard their error output. To look for
      problems, run:

      .. code:: bash

         grep -E 'Error|Could not retrieve catalog' /root/.simp/simp_bootstrap.log.*

      If the last Puppet run did not apply a catalog from the Puppet server,
      :command:`simp bootstrap` reports ``SIMP Bootstrap Failed!`` and leaves
      the Puppet agent disabled. Do not reboot. Fix the errors in the log and
      run :command:`simp bootstrap` again:

      .. code:: bash

         simp bootstrap --no-remove_ssldir

      ``--no-remove_ssldir`` keeps the Puppet certificates that the first run
      created. Without it, :command:`simp bootstrap` stops to ask whether to
      remove them.

      Add any other options that you used for the first run, because
      :command:`simp bootstrap` does not remember them. For example, if you
      used ``-w 10``:

      .. code:: bash

         simp bootstrap -w 10 --no-remove_ssldir

      If you fix the errors without re-running :command:`simp bootstrap`, run
      :command:`puppet agent --enable` before :command:`puppet agent -t`.

#. If you set up a local user to prevent lockout, either through
   :command:`simp config` or by hand as described in :ref:`ug-prevent-lockout`,
   verify that user's access before you reboot, as described in
   :ref:`Verify user access <ug-prevent-lockout-verify-user-access>`.

#. Run :command:`reboot` to restart your system and apply the necessary kernel
   configuration items.

#. After the system restarts, complete the bootstrap process and confirm that
   the server converged, as described in
   :ref:`ug-initial_server_configuration-confirm_converged`.

After rebooting, SIMP-managed security settings have been applied and the SIMP server is ready for
site-specific configuration.

To ``su`` to ``root`` from the  ``simp`` user, you must now use :command:`sudo su - root`.

.. _ug-initial_server_configuration-confirm_converged:

Confirming That the Server Converged
------------------------------------

The server has converged when a Puppet run has nothing left to change. The
Puppet server may take a few minutes to accept agent connections after boot.

#. Run the Puppet agent and print its exit code:

   .. code:: bash

      puppet agent -t; echo "exit code: $?"

   * ``0``: nothing changed and nothing failed. The server has converged.
   * ``2``: Puppet made changes and they all succeeded. This is normal for the
     first run after the reboot. Run the command again.
   * ``1``: the run failed, or did not start. Right after a reboot, the Puppet
     server may not be ready, or another Puppet run may be in progress. Wait a
     few minutes and run the command again. If it still exits ``1``, fix the
     errors in the output first. If the output says that the agent is
     disabled, run :command:`puppet agent --enable`.
   * ``4`` or ``6``: something failed. Fix the errors in the output and run the
     command again.

   Repeat until the exit code is ``0``.

#. Check that no services failed. This command prints nothing when there are no
   failed units:

   .. code:: bash

      systemctl --failed --no-pager --no-legend

These results are expected on a new server:

* Puppet warns ``svckill: Would have killed:`` and lists services, such as
  ``smartd.service``. ``svckill::mode`` defaults to ``warning``, so Puppet only
  reports these services and does not stop them. The warning does not affect
  the exit code. See :ref:`Services_dying`.
* The ``rngd`` service is inactive when the system is in :term:`FIPS` mode. Its
  systemd unit does not start in FIPS mode, and :command:`systemctl status
  rngd` shows that a start condition was not met.

If Puppet makes the same change on every run, the exit code never reaches
``0``. That is a defect. Report it, with the output of the run, as
described in :ref:`help-public-resources`.

Next Steps
----------

* To continue configuring the system, move on to the next section in the :ref:`simp-user-guide`,
  :ref:`Client_Management`.

The following are links to other information in the user guide that are answers to questions sometimes
asked at this time:

* To learn more details about how your system has just been configured see :ref:`gsg-advanced-configuration`.
* To add additional simp modules or you own site modules to the environment :ref:`Updating an Existing Environment<ug-environments-deploying-from-local-repositories>`
* To extract the Full OS to the yum server see :ref:`howto-unpack-dvd`

.. include::  Initial_Server_Configuration/Prevent_Lockout_on_Puppetserver.inc

.. include::  Initial_Server_Configuration/Advanced_Configuration.inc
