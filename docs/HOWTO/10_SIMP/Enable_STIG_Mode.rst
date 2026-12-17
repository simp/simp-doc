.. _howto-enable-stig-mode:

HOWTO Enable STIG Mode on a SIMP System
=======================================

Enabling :term:`STIG` mode in SIMP involves using :ref:`SIMP Compliance
Engine` to apply the STIG-specific :term:`SIMP compliance profile`.

Like everything in :term:`Puppet`, STIG-mode only applies to those nodes that
actively include the correct settings.

Assumptions
-----------

#. You have a fully functional SIMP system up and running per the instructions
   in :ref:`gsg_installation_options`.

#. The :term:`FQDN` of your node is ``stig.your.domain`` and that you only want
   to enable STIG mode for this node. You can use :term:`Hiera` to enable it for
   all nodes if you so choose.

#. You are using the :code:`production` :term:`Puppet Environment`

#. Your node runs RHEL 8, 9 or 10, or Oracle Linux 8 or 9. The STIG profiles
   have no settings for any other OS, so enforcing one there changes nothing.

#. The :github:`simp/pupmod-sicura-simp_enterprise_el_disa` module, which
   contains the STIG profiles, is in your environment's :file:`modules`
   directory under the name ``simp_enterprise_el_disa``. The
   :package:`simp-extras` package installs the module on the SIMP server. See
   :ref:`howto-generate-a-simp-puppetfile` to add it to your environment.

#. You have a regular user named ``stiguser`` that will be used for remote
   access to your system and for escalation of privileges to ``root``. This is
   due to the fact that, by default, SIMP does not allow remote ``root`` access.

Setting up Hiera
----------------

First, we need to create the file
:file:`/etc/puppetlabs/code/environments/production/data/hosts/stig.your.domain.yaml`.
The next few sections describe what should be added to this file to ensure that
:term:`STIG` mode will be activated and that your user can properly login to the
system.

Allowing ``stiguser`` to login
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. code:: yaml

   pam::access::users:
     stiguser:
       origins:
         - ALL

Allow ``stiguser`` to escalate to ``root``
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. code:: yaml

   sudo::user_specifications:
     stiguser_su:
       user_list:
         - stiguser
       cmnd:
         - ALL
       # You should change this to 'true' for full STIG compliance
       # Ensure that you have a working password set first!
       passwd: false
       options:
         # Required for seamless root sudo commands
         role: unconfined_r

Configure selinux to allow ``stiguser`` to run privileged commands
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. code:: yaml

   selinux::login_resources:
     stiguser:
       selinux_user: staff_u
       selinux_mlsrange: "s0-s0:c0.c1023"

Set a GRUB password
^^^^^^^^^^^^^^^^^^^

On every supported OS except RHEL 8, the STIG profiles add the
:pupmod:`simp/simp_grub` module to the node. That module needs a GRUB user name
and a password, and the node's catalog fails to compile without them. The
password replaces any GRUB password that you set when you installed the node.

Choose a user name other than ``root``, the default GRUB user name, because the
STIG requires a unique one.

Generate a password hash:

.. code-block:: bash

   grub2-mkpasswd-pbkdf2

Then add the user name and the part of the output that starts with
``grub.pbkdf2.sha512.``:

.. code-block:: yaml

   simp_grub::admin: "<username>"
   simp_grub::password: "grub.pbkdf2.sha512.10000.<salt>.<hash>"

Place the system in STIG-enforcing mode
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Now that you have ensured that ``stiguser`` can access your system as well
as escalate to an administrative user without being blocked by SELinux, you are
ready to enable STIG-enforcing mode.

First, open the environment's :file:`hiera.yaml`,
:file:`/etc/puppetlabs/code/environments/production/hiera.yaml`, and check that
the SIMP Compliance Engine is the last level of the ``hierarchy``:

.. code-block:: yaml

   - name: SIMP Compliance Engine
     lookup_key: compliance_engine::enforcement

New SIMP environments have this level. If yours does not, follow
:ref:`upgrade-7.0.0-compliance-engine` before you continue.

Then add the following to the ``stig.your.domain.yaml`` file that we have been
editing:

.. code-block:: yaml

   compliance_engine::enforcement:
     - disa:mac-1:classified

Replace ``disa:mac-1:classified`` with the profile for your system's MAC level
and classification. :ref:`SIMP Compliance Engine` lists the profiles and
explains how they combine with ``simp:defaults``.

Next Steps
----------

Applying the changes
^^^^^^^^^^^^^^^^^^^^

At this point, your system is ready to apply the STIG enforcement settings. To
begin enforcement, simply run :command:`puppet agent -t` on the ``stig.your.domain``
node or wait for the next scheduled run of :command:`puppet`.

Escalating privileges
^^^^^^^^^^^^^^^^^^^^^

Remote system access should work as you would expect but there is a new caveat
to how you would normally run ``sudo`` to access the ``root`` account.

Since the STIG requires that all users be in an SELinux context, you will need
to ensure that all administrative users are ``staff_u`` users as we did above.

Once this is complete, you must tell ``sudo`` what context you wish to
transition into when running commands.

The simplest invocation is as follows:

.. code:: bash

   [stiguser@localhost ~]$ sudo su - root

For additional information see the `vendor documentation on confined and unconfined users`_
and/or `Dan Walsh's blog`_.

.. _Dan Walsh's blog: https://danwalsh.livejournal.com/66587.html
.. _vendor documentation on confined and unconfined users: https://docs.redhat.com/en/documentation/red_hat_enterprise_linux/9/html/using_selinux/managing-confined-and-unconfined-users_using-selinux
