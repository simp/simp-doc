.. _Client_Management:


Client Management
=================

This chapter provides guidance to install and configure SIMP clients with the
resources supplied by the SIMP installation.

This guide also assumes that your SIMP server is a :term:`yum` package
repository and that you are configuring the ``production``
:term:`SIMP Omni-Environment`.


System Requirements
-------------------

Client systems should meet the following minimum requirements:

-  Hardware/:term:`Virtual Machine` (VM): Capable of running EL8, EL9 or EL10 x86_64
-  RAM: 2048 MB
-  HDD: 22 GB


Configuring the Puppet Server
-----------------------------

Perform the following actions as ``root`` on the :term:`Puppet Server` **prior**
to attempting to install a client.


Configure DNS
^^^^^^^^^^^^^

In SIMP, numerous and/or large configuration files are distributed via
:program:`rsync` by Puppet to minimize management cost. These managed files presently
include DNS configuration files and can be found at
:file:`/var/simp/environments/production/rsync/{OSTYPE}/{MAJORRELEASE}/bind_dns/default`.

This section is not a complete manual for named. For more complete documentation
on how to set up :program:`named`, see ``named(8)`` and ``named.conf(5)``.

The following configuration steps are for a SIMP-managed setup. However, you
can use an existing DNS infrastructure.

#. Navigate to :file:`/var/simp/environments/production/rsync/{OSTYPE}/{MAJORRELEASE}/bind_dns/default`

#. Modify the :program:`named` files to correctly reflect the environment.

   * The relevant files under :file:`bind_dns/default/` are as follows:

     * :file:`named/etc/named.conf`
     * :file:`named/etc/zones/your.domain`
     * :file:`named/var/named/forward/your.domain.db`
     * :file:`named/var/named/reverse/0.0.10.db`

   * Review :file:`named/etc/named.conf` and update the following:

     * Update the :term:`IP` for allow-query and allow-recursion
     * Delete any unnecessary zone stanzas (i.e. forwarding) if not
       necessary
     * Substitute in the :term:`FQDN` of your domain for all occurrences of
       :code:`your.domain`

   * Add clients to :file:`named/var/named/forward/your.domain.db` and
     :file:`named/var/named/reverse/0.0.10.db` and then rename these files
     to appropriately match your environment.

#. Run :command:`puppet agent -t --tags named` on the Puppet Server to apply
   the changes.
#. Validate DNS and ensure the :file:`/etc/resolv.conf` is updated appropriately.
#. If an :file:`rndc.key` error appears when starting :program:`named`, see the
   `BIND Documentation`_.  Once you have resolved the issue, re-run
   :command:`puppet agent -t` on the Puppet Server to apply.

.. NOTE::

   You can adjust the list of clients in your
   :file:`named/var/named/forward/<your.domain>.db` and
   :file:`named/var/named/reverse/<your reverse domain>.db` files at any time;
   just remember to run :command:`puppet agent -t --tags named` on the Puppet
   server to propagate the updates.


Configure DHCP
^^^^^^^^^^^^^^

.. NOTE::

   The :file:`dhcpd.conf` file was updated in SIMP 6.2 to include logic in the
   :code:`pxeclients` class that determines the appropriate boot loader file on
   the TFTP server, based on whether the client is booting in :term:`UEFI` or
   :term:`BIOS` mode.  If you have configured DHCP using an earlier version of
   SIMP and need to add UEFI support, make sure you update your
   :file:`dhcpd.conf` in the rsync directory, appropriately.

   MAC addresses in the following section need to be lower case letters.

Perform the following actions as ``root`` on the Puppet Server system
prior to attempting to install a client.

Open :file:`/var/simp/environments/production/rsync/<OSTYPE>/Global/dhcpd/dhcpd.conf`
and edit it to suit the necessary environment. Make sure the following is done:

  * The :code:`next-server` setting in the :code:`pxeclients` class block
    points to the IP Address of the :term:`TFTP` server.
  * Create a :code:`subnet` block and edit the following:

    - Make sure the :code:`routers`, :code:`subnet-mask`, and :code:`netmask`
      are correct for your environment.
    - Enter the :code:`hardware ethernet` and :code:`fixed-address` for each
      client that will be kickstarted.  For increased security, it is suggested
      that SIMP environments not allow clients to pick random IP Address in
      a subnet. The MAC address must be associated with and IP Address here.
      (You can add additional ones as needed.)
    - Enter the domain name for option :code:`domain-name`
    - Enter the IP Address of the DNS server for option :code:`domain-name-servers`
    - If this DHCP server is used for PXE booting, make sure each
      :code:`filename` parameter corresponds to the correct boot loader file on
      the TFTP server. If you are using SIMP's :code:`simp::server::kickstart`
      class to manage the TFTP server, the default :code:`filename` values listed
      in the :code:`pxeclients` class of the sample :file:`dhpcd.conf` will be
      correct.

Save and close the file.

Run :command:`puppet agent -t` on the Puppet Server to apply the changes.

.. _PXE_Boot:

.. include:: PXE_Boot.inc

.. _Certificates:

.. include:: Certificates/Certificates.inc
.. include:: Certificates/Official_Certificates.inc


.. _cm-setting-up-the-client:

Setting up the Client
=====================

Existing Clients
----------------

Cloud environments, such as AWS, Azure, OpenStack, and GCE do not need to follow
the PXE model shown below. Likewise, pre-existing physical clients can be
integrated into the SIMP environment using the method outlined in this section.

The SIMP system contains a bootstrap script, :file:`bootstrap_simp_client`,
that the client downloads from the server. You should examine the script to
determine if it meets your needs as written but, in general, it should be well
suited to most applications.

Complete each of the following steps in order.

.. _cm-serve-bootstrap-script:

Serve the Bootstrap Script from the Puppet Server
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:file:`bootstrap_simp_client` ships in :pupmod:`simp/simp` and is published in
:file:`/var/www/ks` by the :code:`simp::server::kickstart` class. The default
``simp`` scenario does not include that class, so nothing serves
``/ks/bootstrap_simp_client`` until you add it. If you have already added
:code:`simp::server::kickstart` for PXE booting (see
:ref:`Setting_Up_Kickstart`), skip to :ref:`cm-prepare-existing-client`.

Perform the following actions as ``root`` on the :term:`Puppet Server`:

#. Add :code:`simp::server::kickstart` to the existing :code:`simp::classes`
   list in the Puppet server's :term:`Hiera` file (by default
   :file:`/etc/puppetlabs/code/environments/production/data/hosts/{puppet.your.domain}.yaml`).

   :code:`simp::server::kickstart` also manages a DHCP server and a TFTP server
   by default. If this server does not provide them for PXE booting, turn them
   off:

   .. code-block:: yaml

      simp::classes:
        - 'simp::server'
        - 'simp::server::kickstart'

      # Only when this server does not also provide DHCP and TFTP for PXE
      # booting:
      simp::server::kickstart::manage_dhcp: false
      simp::server::kickstart::manage_tftpboot: false

#. Run :command:`puppet agent -t`.

The web server listens on port 443. When :code:`simp_options::firewall` is
``true``, the firewall allows that port only from the networks in
:code:`simp_options::trusted_nets`, so the client's address must be in that
list.

.. _cm-prepare-existing-client:

Prepare the Client
^^^^^^^^^^^^^^^^^^

:file:`bootstrap_simp_client` configures and runs an existing Puppet agent; it
does not install any packages.

.. WARNING::

   Unless SELinux is disabled on the client, :file:`bootstrap_simp_client`
   runs :command:`fixfiles -f relabel`. That deletes everything in
   :file:`/tmp`, including files of running services and users, and relabels
   the whole filesystem, which can take a long time on a large one. Save
   anything you need from :file:`/tmp` and plan a maintenance window.

Before you run it:

#. Make sure that the client's :term:`FQDN` resolves, forward and reverse, and
   that the client can resolve the Puppet server (see `Configure DNS`_).

#. Create the client's infrastructure keypair on the Puppet server, as
   described in :ref:`Certificates`. Otherwise, the client's Puppet runs fail
   to copy the keypair, and every resource that depends on it is skipped.

#. As ``root`` on the client, enable the same :term:`EPEL`, :term:`OpenVox`
   and SIMP repositories as the server (see
   :ref:`gsg-installing_simp_from_a_repository`), using the same OpenVox major
   version as the server. Then install the Puppet agent:

   .. code-block:: bash

      dnf install -y openvox-agent

.. _cm-prevent-client-lockout:

Prevent Lockout on the Client
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

On the server, ``simp config`` gives a local user ``ssh`` and ``sudo`` access
(see :ref:`ug-prevent-lockout`), but it writes those settings only to the
server's Hiera file. Nothing does the same for clients. By default, once
:file:`bootstrap_simp_client` has run, SIMP on the client:

* Uses ``pam_access`` to deny logins to users it does not explicitly allow,
  for example through :code:`pam::access::users`. ``sudo`` checks the same
  rules, so ``sudo`` in an ``ssh`` session that was already open fails with
  ``sudo: PAM account management error: Permission denied``. Keeping an
  ``ssh`` session open does not let you get back to ``root``.
* Sets ``sshd``'s ``AuthorizedKeysFile`` to :file:`/etc/ssh/local_keys/%u`, so
  keys in :file:`~/.ssh/authorized_keys` no longer work.

To keep access through a local, non-root user (``userx`` in these examples),
do the following **before** you run :file:`bootstrap_simp_client`.

#. On the Puppet server, add the following to the client's Hiera file,
   :file:`/etc/puppetlabs/code/environments/production/data/hosts/{client.fqdn}.yaml`.
   :file:`data/default.yaml` applies to every host in the environment, so
   settings there give ``userx`` access to every host. If you use it, give
   ``userx`` a password and set ``passwd: true``.

   .. code-block:: yaml

      # Add a PAM remote access rule
      pam::access::users:
        # The user to add
        userx:
          # Allow access from everywhere
          origins:
            - ALL

      # Add sudo user rules
      sudo::user_specifications:
        # Any unique name
        userx_su:
          # The users to which to apply this sudo rule
          user_list:
            - userx
          # The commands that the user is allowed to run
          cmnd:
            - ALL
          # Whether or not the user must use a password. Use true if userx
          # has a password.
          passwd: false
          options:
            role: unconfined_r

#. If ``userx`` logs in with an SSH key, copy the key to the SIMP-managed
   location as ``root`` on the client:

   .. code-block:: bash

      mkdir -p /etc/ssh/local_keys
      chmod 755 /etc/ssh/local_keys
      cp ~userx/.ssh/authorized_keys /etc/ssh/local_keys/userx
      chmod 644 /etc/ssh/local_keys/userx

Bootstrap the Client
^^^^^^^^^^^^^^^^^^^^

#. As ``root`` on the client, download the bootstrap script and print its
   checksum:

   .. code-block:: bash

      curl -k -O https://<puppet.server.fqdn>/ks/bootstrap_simp_client
      sha256sum ./bootstrap_simp_client

#. ``curl -k`` skips the certificate check, so make sure that you have the
   server's copy of the script. As ``root`` on the Puppet server, run the
   following and check that the checksum matches:

   .. code-block:: bash

      sha256sum /var/www/ks/bootstrap_simp_client

#. As ``root`` on the client, run the bootstrap script:

   .. code-block:: bash

      # Use the puppet provided ruby for a guaranteed compatible version
      /opt/puppetlabs/puppet/bin/ruby ./bootstrap_simp_client \
        --puppet-server <puppet.server.fqdn> \
        --puppet-ca <puppet.server.fqdn> \
        --debug \
        --print-stats

   Run :command:`/opt/puppetlabs/puppet/bin/ruby ./bootstrap_simp_client
   --help` for the other options. The script writes a detailed log to
   :file:`/root/puppet.bootstrap.log`.

#. The script retries its Puppet runs until the client's certificate is
   signed. By default, Puppet does not autosign certificates. As ``root`` on
   the Puppet server, sign the client's certificate request promptly:

   .. code-block:: bash

      puppetserver ca list
      puppetserver ca sign --certname <puppet.agent.fqdn>

   The script prints ``Puppet bootstrap successfully completed.`` when it
   finishes.

   .. IMPORTANT::

      ``--max-seconds`` (30 minutes by default) limits the whole bootstrap:
      waiting for the certificate to be signed, the filesystem relabel and all
      of the Puppet runs. If it runs out, the script stops with ``Failed to
      complete Puppet bootstrap within 1800 seconds`` and leaves the client
      partly configured, and running it again clears :file:`/tmp` again. On a
      client with a large filesystem to relabel, raise ``--max-seconds``.

Verify Access and Reboot the Client
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. WARNING::

   **DO NOT REBOOT THE CLIENT BEFORE VERIFYING USER ACCESS USING A NEW SSH
   SESSION**

#. As ``root`` on the client, restart ``sshd``, so that the next step tests
   the configuration that SIMP wrote. :pupmod:`simp/ssh` older than 11.0.3
   does not restart ``sshd`` when SIMP changes its configuration, and the
   version in the ``production`` environment can be older than the packaged
   one. The restart does not close open SSH sessions:

   .. code-block:: bash

      systemctl restart sshd

#. Using a **NEW SSH SESSION** (do NOT close your working session):

   * Log in to the client as ``userx``
   * ``sudo su - root``

   If either fails, do not reboot or log out of your working session until you
   resolve the problem.

#. Reboot the client to enact the kernel-level enforcement changes. The script
   does not reboot the client itself.

#. Log back in as ``userx`` and run ``sudo su - root`` to re-verify access.

PXE Booting
-----------

The following lists the steps to :term:`PXE` boot the system and set up the
client.

#. Set up your client's boot settings to boot off of the network.
#. Make sure the :term:`MAC` address of the client is set up in :term:`DHCP`
   (see `Configure DHCP`_ for more info.)
#. Restart the system.
#. Once the client installs, reboots, and begins to bootstrap, it will check in
   for the first time.
#. By default, Puppet will not autosign Puppet certificates, so the agent
   initially runs with ``--waitforcert`` enabled.  This means the client will
   check in every 30 seconds for a signed certificate.  Log on to the Puppet
   master and run ``puppetserver ca sign --certname <puppet.agent.fqdn>``.

Upon successful deployment of a new client, it is highly recommended that
:ref:`LDAP administrative accounts <Managing LDAP Users>` be created.

.. _cm-troubleshoot-puppet-issues:

Troubleshooting Puppet Issues
-----------------------------

If the client has been kickstarted, but is not communicating with the Puppet
master, try the following options:

* Check the forward and reverse :term:`DNS` entries on the client and server;
  both must be correct. The :command:`nslookup` command will help here.
* Check the time on the systems. More than an hour's difference will cause
  serious issues with certificates.
* Remove :file:`/etc/puppetlabs/puppet/ssl` on the client system; run
  :command:`puppetserver ca clean --certname <CLIENT.FQDN>` on the
  Puppet Server and try again.

If you are getting permission errors, make sure the SELinux context is correct
on all files, as well as the owner and group permissions.

.. _cm-troubleshoot-cert-issues:


Troubleshooting Certificate Issues
----------------------------------

If host certificates do not appear to be working, ensure that all certificates
verify against the installed :term:`CA` certificates.

The table below lists the steps to determine which certificates are working and
which are not.

#. Navigate to :file:`/var/simp/environments/production/site_files/pki_files/files/keydist/`
#. Run :command:`find . -name "*<YOUR.DOMAIN>.pub” -exec openssl verify -CApath cacerts {} \;`

   The screen displays ``./<Host Name>.<Your.Domain>/<Hostname>.<Your.Domain>.pub: OK``
   If anything other than OK appears for each host, analyze the error and ensure
   that the CA certificates are correct.

   If the ``TXT_DB`` error number **2** appears, revoke the certificate that is
   being regenerated. The table below lists the steps to revoke the certificate.

#. Navigate to the directory containing the CA certificates.  For the FakeCA,
   it is :file:`/var/simp/environments/production/FakeCA/`.  The directory
   should contain the file :file:`default.cnf`.

#. Run

   .. code-block:: bash

     OPENSSL_CONF=default.cnf openssl ca -revoke /var/simp/environments/production\
     /site_files/pki_files/files/keydist/*<Host to Revoke>*/*<Host to Revoke>*.pub

.. _BIND Documentation: https://www.isc.org/bind/
