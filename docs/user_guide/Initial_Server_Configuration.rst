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
      run :command:`simp bootstrap` again. If you fix them without re-running
      :command:`simp bootstrap`, run :command:`puppet agent --enable` before
      :command:`puppet agent -t`.

#. If you set up a local user to prevent lockout, either through
   :command:`simp config` or by hand as described in :ref:`ug-prevent-lockout`,
   verify that user's access before you reboot, as described in
   :ref:`Verify user access <ug-prevent-lockout-verify-user-access>`.

#. Run :command:`reboot` to restart your system and apply the necessary kernel
   configuration items.

#. After the system restarts, run :command:`puppet agent -t` to complete the
   bootstrap process. The Puppet server may take a few minutes to accept agent
   connections after boot.

After rebooting, SIMP-managed security settings have been applied and the SIMP server is ready for
site-specific configuration.

To ``su`` to ``root`` from the  ``simp`` user, you must now use :command:`sudo su - root`.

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
