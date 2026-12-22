.. _gsg-installing_simp_from_an_iso:

Installing SIMP from an ISO
===========================

SIMP can be installed from a bootable ISO, which provides many advantages:

* Provides a ready-to-go OS, Puppet server, and SIMP installation
* Suitable for use in network-isolated enclaves/offline environments
* Ensures OS is configured with compliance-relevant install-time options:

  * The :ref:`ig-disk-partitioning` scheme is compatible with most security
    guides
  * The OS will boot in :term:`FIPS` mode
  * Disks will be encrypted

    * (Please note the important caveats in the :ref:`ig-disk-encryption`
      section)


Obtaining a SIMP ISO file
-------------------------

You can obtain a SIMP installation ISO using one of the following methods:

#. Downloading an ISO image file

   * SIMP 7 ISOs for EL9 are attached to the `simp-core releases`_, with their
     checksums and package lists.  See :ref:`gsg-iso-joining_the_parts` if the
     ISO is split.
   * Older releases are available at https://download.simp-project.com/simp/ISO/

#. *[Advanced]* :ref:`gsg-building_a_simp_iso` for yourself

   * The contents of the ISO can be customized to your preferences.
   * This is the only way to obtain a SIMP ISO that installs a licensed
     commercial OS, such as Red Hat Enterprise Linux (:term:`RHEL`).

.. _simp-core releases: https://github.com/simp/simp-core/releases


.. _gsg-iso-joining_the_parts:

Joining a split ISO
^^^^^^^^^^^^^^^^^^^

GitHub limits release files to 2 GiB, so a larger ISO is split into files that
end in ``.part1``, ``.part2`` and so on.  Download all of the parts and the
``.sha256`` file to one directory.  Then join the parts and check the result:

.. code-block:: bash

   iso=SIMP-<version>-<OS>-x86_64.iso
   cat "${iso}".part* > "${iso}"
   sha256sum -c "${iso}.sha256"

On Windows, join them in a Command Prompt, and compare the checksum with the
first line of the ``.sha256`` file:

.. code-block:: bat

   copy /b <iso>.part1+<iso>.part2 <iso>
   certutil -hashfile <iso> SHA256


.. _gsg-iso-contents:

What the ISO includes
^^^^^^^^^^^^^^^^^^^^^

The ISO is not a full copy of the OS.  A SIMP server that is installed from it
copies its packages to :file:`/var/www/yum`, and serves them to its clients.
So the ISO has the packages for both:

* The OS installer, and a minimal OS with the Red Hat Compatible Kernel and
  hardware firmware
* OpenVox, OpenVoxDB, and the SIMP modules and tools
* The packages that a SIMP server needs, such as the web, DHCP, DNS, TFTP and
  LDAP servers
* The packages that SIMP's modules and compliance profiles install on servers
  and clients
* Everything that those packages depend on

It leaves out, among others:

* Graphical desktops and most desktop applications
* Compilers, most development (``-devel``) packages, and :program:`dkms`
* Container tools, such as :program:`podman`
* Database servers other than PostgreSQL
* 32-bit (``i686``) packages
* The Unbreakable Enterprise Kernel (``kernel-uek``), on ISOs that are built
  from Oracle Linux

The ``.rpms.txt`` file with each release lists every package on the ISO.

If your systems need other packages, you can either:

* Give them access to another repository, such as a mirror of the OS vendor's
  repositories
* Build an ISO that has them.  See :ref:`gsg-choosing_packages` for how to
  change the package list, and :ref:`gsg-building_a_simp_iso` for the whole
  process.


.. _gsg-iso-installing_the_os:

Installing the OS
-----------------

A SIMP ISO will install its OS + SIMP on any host that supports the underlying
operating system.

Install as follows:

#. Boot the system using the SIMP ISO.

   The ISO will load into a screen of boot options.  The presentation will
   differ, depending on the boot firmware and ISO OS:

   .. |bios_boot_options|           image:: ../../../images/screenshots/simp_boot_options.png
      :alt: SIMP boot options screen (BIOS)
   .. |efi_grub2_boot_options|      image:: ../../../images/screenshots/simp_boot_options_efi__grub2.png
      :alt: SIMP boot options screen (UEFI, el7)
   .. |efi_grub2_boot_options_submenu| image:: ../../../images/screenshots/simp_boot_options_efi__grub2_submenu.png
      :alt: SIMP boot options screen (UEFI, el7)


   +----------------+----------------------------------+
   | BIOS           | |bios_boot_options|              |
   +----------------+----------------------------------+
   | UEFI           | |efi_grub2_boot_options|         |
   +----------------+----------------------------------+
   | UEFI (submenu) | |efi_grub2_boot_options_submenu| |
   +----------------+----------------------------------+


#. Press *Enter* to boot the standard SIMP installer, or customize the
   installation using the boot options.

   .. NOTE::

      For details about how SIMP implements disk encryption (enabled by
      default), see: :ref:`ig-disk-encryption`.

#. Once installation starts, you may see the graphical interface spawn.

   .. WARNING::

      You should NOT interact with the GUI **unless** you have elected to manage
      your own disk partitions (e.g., ``simp-prompt``).

   .. NOTE::

      If you have opted to manage your own disk partitions with
      (e.g., ``simp-prompt``), follow the GUI instructions to enter your
      partition scheme.

      For example, using SIMP for CentOS 7:

        #. Click the ``INSTALLATION DESTINATION`` button
        #. Configure the desired partitioning
        #. Click the ``DONE`` button to finalize your disk selections
        #. Click the ``Begin Installation`` button on the main GUI page to
           continue.

      No further GUI interaction will be required.

   .. TIP::

      When applying disk encryption (enabled by default), the system may seem
      to pause and display messages about increasing entropy. You can speed up
      the installation by pressing random keys on the keyboard for a bit (this
      will generate additional entropy).

#. Near the end of the installation, the installer switches to a text console.
   On an encrypted install, it first asks for a disk recovery passphrase, which
   lets rescue mode unlock the disk without extracting the key from
   :file:`/boot`.  The passphrase must meet the password rules in step a below,
   and can only have ASCII characters.  Press :kbd:`Enter` to skip it.  To add
   one later, see :ref:`ig-disk-encryption-recovery`.  The installer then asks
   for two passwords:

   a. The password for the local ``simp`` user.  The ``root`` account has no
      password and is locked, so ``simp`` is the account you log in with.
      The prompt lists the password rules: at least 15 characters, with an
      uppercase letter, a lowercase letter, a digit and a symbol; no more
      than 2 identical characters or 3 characters of the same class in a
      row; no sequence longer than 4 characters; and not the user name.
   b. The GRUB password.  It must be at least 15 characters long.  GRUB asks
      for it when someone edits a boot entry, not to boot the system.

   .. IMPORTANT::

      Unless the installer is booted with both password boot parameters
      described in :ref:`gsg-iso-unattended-installs`, every installation
      from the ISO, including the default ``simp`` boot option and the
      ``linux-min`` options, stops at these prompts and waits for input.
      There is no timeout.  The prompts are on the video console (``tty6``),
      so an installation on a serial console, or on a VM with no display,
      cannot answer them and does not finish without both parameters.

      If a password typed at the ``simp`` prompt is rejected, for example
      because the two entries don't match or it fails the password quality
      checks, the installer asks again.  After three failed attempts, it
      prints a warning and finishes without a ``simp`` password.  ``root``
      is locked, so nobody can log on until you set the ``simp`` password
      from rescue mode, as described in the last step below.

      If the GRUB password cannot be read, the installer prints a warning
      and finishes without one.  Set it later, as described in the last step
      below.

   .. NOTE::

      See the :ref:`faq-password-complexity` FAQ for tips on setting a
      functional password.

#. When the installation is complete, the system will restart automatically.

   .. NOTE::

      When the system boots, it may display: ``error on start module sha1 not
      found could not insert sha_256 [...]``. This is expected and is a known
      issue.

#. Log on as ``simp``.  To get a ``root`` shell, run :command:`sudo su - root`.

   * To set a ``root`` password, set ``simp::root_user::hashed_password`` in
     :term:`Hiera` after you configure SIMP.
   * Single-user (rescue and emergency) mode needs the ``root`` password.
     While ``root`` is locked, recover the system, for example to set the
     ``simp`` password, by booting installation media in rescue mode instead:

     * **UEFI, and BIOS on EL10:** boot the SIMP ISO and choose
       ``Rescue installed system`` from the ``Other Options`` submenu.
     * **BIOS on EL8 and EL9:** the SIMP ISO's BIOS boot menu has no rescue
       entry.  Boot the OS vendor's installation media and use its rescue
       option.

     On an encrypted install, which the default ``simp`` and ``linux-min``
     boot options create, rescue mode asks for the disk passphrase.  Type the
     disk recovery passphrase.  If the system has none, unlock the disk with
     the key in :file:`/boot` instead.  :ref:`ig-disk-encryption-rescue`
     describes both.
   * By default, the next step, :command:`simp config`, adds the
     :pupmod:`simp/simp_grub` module to the SIMP server with a new, generated
     GRUB password, and Puppet manages the GRUB password from then on.  The
     generated password replaces the one you set during the installation.
     To change it, set ``simp_grub::password`` in the SIMP server's host YAML
     file,
     :file:`/etc/puppetlabs/code/environments/production/data/hosts/<server_fqdn>.yaml`,
     where :command:`simp config` wrote it.  Generate the hash with:

     .. code-block:: bash

        grub2-mkpasswd-pbkdf2

     Use the part of the output that starts with ``grub.pbkdf2.sha512.``.
     :pupmod:`simp/simp_grub` also accepts the password in plain text and
     hashes it itself, but then the plain-text password is stored in Hiera.
     The new password takes effect on the next Puppet run.

     Don't use :command:`grub2-setpassword` on a host that applies
     :pupmod:`simp/simp_grub`.  :command:`grub2-setpassword` writes the
     ``root`` password to :file:`user.cfg`.  :pupmod:`simp/simp_grub` writes
     the password of ``simp_grub::admin``, which is ``root`` by default, to
     :file:`/etc/grub.d/02_puppet_managed_users`, which :file:`grub.cfg`
     reads later.  GRUB then accepts only the :pupmod:`simp/simp_grub`
     password, whichever of the two you set last.  The installer also writes
     the GRUB password that you set during the installation to
     :file:`user.cfg`, so that password stops working once Puppet applies
     :pupmod:`simp/simp_grub`.  Puppet does not change :file:`user.cfg`.
     :pupmod:`simp/simp_grub` 2.2.0 and later logs a warning on every Puppet
     run while :file:`user.cfg` sets a different password for the managed
     user; earlier versions report nothing.
   * On a host that does not apply :pupmod:`simp/simp_grub`, change the GRUB
     password with :command:`grub2-setpassword`.

   See :ref:`Managing GRUB Users <grub_user_management>` for more information
   about :pupmod:`simp/simp_grub`.

.. _gsg-iso-unattended-installs:

Unattended installs
-------------------

Two optional boot parameters supply the ``simp`` and GRUB passwords as
hashes, so that the installer does not ask for them on the console.  Use them
to install on a serial console, on a VM with no display, or with nobody at the
console.  The installer still asks for any password whose parameter is not
given, so give both parameters to skip both prompts.

.. list-table::
   :header-rows: 1
   :widths: 30 35 35

   * - Parameter
     - Value
     - What the installer does with it
   * - ``simp_password_hash=``
     - A SHA-512 crypt hash, which starts with ``$6$``
     - Sets it as the ``simp`` user's password with :command:`usermod -p`
   * - ``simp_grub_password_hash=``
     - A PBKDF2 hash, which starts with ``grub.pbkdf2.sha512.``
     - Writes it to :file:`user.cfg` next to each :file:`grub.cfg` that
       loads that file, as the GRUB password prompt does

.. IMPORTANT::

   With both parameters, the installer does not ask for a disk recovery
   passphrase either, and no boot parameter sets one.  On an encrypted install,
   add one after the installation, as described in
   :ref:`ig-disk-encryption-recovery`, so that rescue mode can unlock the disk.

Generating the hashes
^^^^^^^^^^^^^^^^^^^^^

Generate the hashes on any EL host.  Both commands ask for the password
twice.

* For ``simp_password_hash``, run:

  .. code-block:: bash

     openssl passwd -6

  Use the whole output line, for example
  ``$6$mik.2IW7QQLxOZRG$bcbJcz9n...``.  A hash with a ``rounds=`` field, such
  as ``$6$rounds=10000$...``, is also accepted.  Other formats, such as the
  yescrypt (``$y$``) hashes that some systems create by default, are refused,
  because the ISO installs the system in FIPS mode by default and those
  hashes don't work there.

* For ``simp_grub_password_hash``, run:

  .. code-block:: bash

     grub2-mkpasswd-pbkdf2

  Use the part of the output that starts with ``grub.pbkdf2.sha512.``.

The installer sets a hash as it is, so the password quality checks that the
console prompt applies are not run on it.  Choose a password that meets the
rules listed in the installation steps above, or your site's own policy.

Adding the parameters to the boot entry
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Add the parameters to the installer's boot entry, alongside the options that
the entry already has, such as ``fips=1``:

* **BIOS on EL8 and EL9 (isolinux):** at the ``boot:`` prompt, type the name
  of the boot option followed by the parameters, without quotes:

  .. code-block:: none

     simp simp_password_hash=<SIMP_HASH> simp_grub_password_hash=<GRUB_HASH>

  isolinux passes the value on unchanged.  Don't put quotes around it:
  isolinux passes the quotes on too, and the installer then does not
  recognize the parameter and asks for the password on the console.

* **UEFI, and BIOS on EL10 (GRUB):** select the boot entry, press ``e``, and
  add the parameters to the end of the line that starts with ``linuxefi``
  (UEFI) or ``linux`` (BIOS on EL10).  Single-quote the whole
  ``simp_password_hash`` argument.  For the default ``simp`` entry on UEFI,
  the line becomes:

  .. code-block:: none

     linuxefi /images/pxeboot/vmlinuz inst.ks=cdrom:/ks/dvd/auto.cfg fips=1 simp_disk_crypt simp_install=auto 'simp_password_hash=<SIMP_HASH>' simp_grub_password_hash=<GRUB_HASH>

  and on BIOS on EL10:

  .. code-block:: none

     linux /images/pxeboot/vmlinuz inst.ks=cdrom:/ks/dvd/auto.cfg fips=1 simp_disk_crypt simp_install=auto 'simp_password_hash=<SIMP_HASH>' simp_grub_password_hash=<GRUB_HASH>

  Replace ``<SIMP_HASH>`` and ``<GRUB_HASH>`` with the hashes, keeping the
  single quotes.

  Press :kbd:`Ctrl+x` or :kbd:`F10` to boot.  Without the single quotes,
  or with double quotes, GRUB expands each ``$`` in the hash as a variable
  reference, which removes parts of the hash, so the installer receives a
  different value and stops with an error.  GRUB removes the quotes before
  passing the argument on.  The GRUB hash contains no ``$``, so it doesn't
  need quotes.

The SIMP ISO's boot menus wait for a selection, with no timeout.  For an
installation with nobody at the console, add the parameters to a boot entry
in the ISO's menus and make that entry the default, with a timeout, for
example in an ISO you build yourself (see :ref:`gsg-building_a_simp_iso`).
The menus are in :file:`isolinux/isolinux.cfg` (BIOS on EL8 and EL9),
:file:`EFI/BOOT/grub.cfg` (UEFI) and :file:`boot/grub2/grub.cfg` (BIOS on
EL10).  The same quoting rules apply there as at the boot prompt.  Anyone who
can read the ISO can then read the hashes.

What the installer checks
^^^^^^^^^^^^^^^^^^^^^^^^^

The installer checks both values before it partitions the disk.  If either
value is not a hash in the expected format, including an empty value or one
that GRUB changed because it was not quoted, the installation stops at that
point.  The console shows an ``ERROR:`` line naming the parameter above
the installer's error report.  The installer does not restart the system:
restart it and correct the boot entry.

If :command:`usermod` cannot set the ``simp`` password from a valid hash, the
installer prints a warning and asks for the password on the console instead.

If no :file:`grub.cfg` on the installed system loads :file:`user.cfg`, the
GRUB hash cannot be applied.  The installer prints a warning, logs it to
:file:`/root/postinstall.err`, and finishes without a GRUB password; when the
hash was given as a boot parameter, it doesn't wait for a key press.  Set the
GRUB password after the installation as described in the last step of
:ref:`Installing the OS <gsg-iso-installing_the_os>`.

.. IMPORTANT::

   Like a GRUB password typed at the prompt, a password set with
   ``simp_grub_password_hash`` is written to :file:`user.cfg`, so it stops
   working once Puppet applies :pupmod:`simp/simp_grub` to the host.  On
   those hosts, set the GRUB password with ``simp_grub::password`` instead, as
   described in the last step of
   :ref:`Installing the OS <gsg-iso-installing_the_os>`.
   ``simp_grub::password`` accepts the same ``grub.pbkdf2.sha512.`` hash.
   :pupmod:`simp/simp_grub` 2.2.0 and later logs a warning on every Puppet run
   while the two passwords differ.

Protecting the hashes
^^^^^^^^^^^^^^^^^^^^^

Treat the hashes like entries in :file:`/etc/shadow`.  During the
installation, the kernel command line, including the hashes, is readable in
:file:`/proc/cmdline`.  The installer's logs record the kernel command line,
and the installer copies them to :file:`/var/log/anaconda/` on the installed
system.

.. include:: ../jump_to_config.inc
