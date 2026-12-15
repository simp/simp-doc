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

   * Official releases are available at https://download.simp-project.com/simp/ISO/

#. *[Advanced]* :ref:`gsg-building_a_simp_iso` for yourself

   * The contents of the ISO can be customized to your preferences.
   * This is the only way to obtain a SIMP ISO that installs a licensed
     commercial OS, such as Red Hat Enterprise Linux (:term:`RHEL`).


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

#. Near the end of the installation, the installer switches to a text
   console.  If it encrypted the disk, it first asks for a disk recovery
   passphrase.  The system unlocks the disk by itself at boot, so it doesn't
   ask for this passphrase then, but rescue mode needs it to unlock the disk.
   The passphrase must meet the same rules as the ``simp`` password, which the
   prompt lists, and can only contain printable ASCII characters.  To skip it,
   press :kbd:`Enter` at the first prompt; you can add one later.  See
   :ref:`ig-disk-encryption-recovery-passphrase`.

   Then the installer asks for two passwords:

   a. The password for the local ``simp`` user.  The ``root`` account has no
      password and is locked, so ``simp`` is the account you log in with.
   b. The GRUB password.  It must be at least 15 characters long.  GRUB asks
      for it when someone edits a boot entry, not to boot the system.

   .. IMPORTANT::

      Every installation from the ISO, including the default ``simp`` boot
      option and the ``linux-min`` options, stops at these prompts and waits
      for input.  There is no timeout.  The prompts are on the video console
      (``tty6``), so an installation on a serial console, or on a VM with no
      display, cannot answer them and does not finish, on any release.

      What happens when a password typed at the prompt is rejected, for
      example because the two entries don't match or it fails the password
      quality checks, depends on the release:

      * **EL8:** the installer keeps asking until a password is set.
      * **EL9 and EL10:** after three failed attempts, the installer prints a
        warning and finishes without a ``simp`` password.  ``root`` is locked,
        so nobody can log on until you set the ``simp`` password from rescue
        mode, as described in the last step below.

      On every release, if the GRUB password cannot be read, the installer
      prints a warning and finishes without one.  Set it later, as described
      in the last step below.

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
     boot options create, choose ``1) Continue`` and type the disk recovery
     passphrase when rescue mode asks for it.  Rescue mode then mounts the
     system under :file:`/mnt/sysroot`.  If the system has no recovery
     passphrase, choose ``3) Skip to shell`` and unlock the disk with the key
     in :file:`/boot` instead.  Both are described in
     :ref:`ig-disk-encryption-rescue`.  See :ref:`ig-disk-encryption` for how
     the key is stored.
   * By default, the next step, :command:`simp config`, adds the
     :pupmod:`simp/simp_grub` module to the SIMP server with a GRUB password,
     and Puppet manages the GRUB password from then on.  To change it, set
     ``simp_grub::password`` in the SIMP server's host YAML file,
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
     password, whichever of the two you set last, and later Puppet runs do
     not change or report anything.  The installer also writes the GRUB
     password that you set during the installation to :file:`user.cfg`, so
     that password stops working once Puppet applies
     :pupmod:`simp/simp_grub`.
     `simp/pupmod-simp-simp_grub#111
     <https://github.com/simp/pupmod-simp-simp_grub/issues/111>`__ tracks
     this.
   * On a host that does not apply :pupmod:`simp/simp_grub`, change the GRUB
     password with :command:`grub2-setpassword`.

   See :ref:`Managing GRUB Users <grub_user_management>` for more information
   about :pupmod:`simp/simp_grub`.

.. include:: ../jump_to_config.inc
