.. _ig-disk-encryption:

Disk Encryption
---------------

The default :term:`ISO` and kickstart files in SIMP encrypt the first physical
volume, if the ``simp_disk_crypt`` option is provided at the boot command line
or, on an EFI system, one of the menu options that enable disk encryption is
selected.

.. WARNING::

   The system is set to **automatically** decrypt at boot! This means that the
   password is embedded in the :term:`initrd` file.

.. NOTE::

   The ``/boot`` directory is **not** encrypted, since that would prevent the
   system from booting automatically.

Method
^^^^^^

When enabled, SIMP implements disk encryption, with automatic decryption, so
that users have the option to use their own keys in the future. Alternatively,
users may remove the system local keys and require that a password be entered
at each boot.

The primary goal of providing automatic decryption was to give users a clean
and seamless experience when using the initial system. It is understood that
this is not best practice since automatic decryption of the disks requires the
system to embed the password files in the system :term:`initrd`.

Disk encryption was not enabled by default for two reasons. The first is that
it can take an unacceptable amount of time to build a system if enough entropy
is not present. The second is that a lot of hardware contains the ability to
encrypt the disk at that level. If this is present, the utility of a second
layer of disk encryption is not necessarily warranted or a good idea.

Implementation
^^^^^^^^^^^^^^

The system keys are referenced in ``/etc/crypttab`` and, by default, reside at
``/etc/.cryptcreds``. At build time, these files are copied into all
:term:`initrd` files present on the system. This ensures that all kernels can
successfully boot the system.

The ``/etc/dracut.conf`` file is also updated to ensure that any new kernel
loads will be able to boot successfully.

.. WARNING::

   The ``/etc/.cryptcreds`` file **is** encrypted when the system is off.
   However, a copy is in the unencrypted :term:`initrd` files in ``/boot`` and
   should not be considered secure from physical access to the raw disk image.

.. NOTE::

   Please be aware that **all** characters in the ``/etc/.cryptcreds`` file are
   part of the password. The lack of a trailing newline is **very** important.

.. _ig-disk-encryption-recovery:

Setting a Disk Recovery Passphrase
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

The key in :file:`/etc/.cryptcreds` is a random string of 256 characters that
the installer never shows.  A disk recovery passphrase is a second key, one
that you can type, for unlocking the disk in rescue mode.  The system still
unlocks the disk with :file:`/etc/.cryptcreds` when it boots, and does not ask
for the passphrase.

An encrypted install from the ISO asks for the passphrase on the console,
before it asks for the ``simp`` and GRUB passwords.  The passphrase must meet
the same rules as the ``simp`` password, which the prompt and
:ref:`gsg-iso-installing_the_os` list, and can only have ASCII letters, digits,
symbols and spaces.  It is not stored anywhere else, so keep a copy in a secure
place off the system.

A network (:term:`PXE`) install that uses ``simp_disk_crypt`` asks for the
passphrase too, with the same rules.  It asks near the end of the install, on
the virtual console ``tty6`` (:kbd:`Alt+F6`), so you cannot answer over a serial
console.  Press :kbd:`Enter` within 2 minutes at each prompt, or the install
continues without a passphrase.  Typing does not restart the 2 minutes.

These systems have no recovery passphrase until you add one:

* :ref:`Unattended installs <gsg-iso-unattended-installs>`, with both
  ``simp_password_hash`` and ``simp_grub_password_hash`` on the boot command
  line.  The installer does not ask for the passphrase, and no boot parameter
  sets it.
* Installs where someone pressed :kbd:`Enter` at the prompt to skip it.
* Network installs where nobody answered the prompt in time.
* Systems installed from an ISO, or with network kickstart files, that did not
  have this prompt.

In the first three cases, the installer also records a warning, and the command
that adds a passphrase, in :file:`/root/postinstall.err`.

To add a recovery passphrase to an installed system, run these commands as
``root``:

#. Find the encrypted device in :file:`/etc/crypttab`:

   .. code-block:: bash

      dev=$(awk '$3 == "/etc/.cryptcreds" {print $2}' /etc/crypttab)
      echo "$dev"

   The output must be a single ``UUID=<uuid>``.  If it is empty, the system
   does not unlock its disk with :file:`/etc/.cryptcreds`, and these steps do
   not apply.

#. Add the passphrase:

   .. code-block:: bash

      cryptsetup luksAddKey --key-file /etc/.cryptcreds "$dev"

   :command:`cryptsetup` asks for the new passphrase twice, and checks it
   against the password policy in :file:`/etc/security/pwquality.conf`.  If it
   reports ``Password quality check failed``, it has added nothing: run the
   command again with a passphrase that meets the policy.  Use only ASCII
   characters, because rescue mode may encode others differently.

#. Check that the passphrase unlocks the disk:

   .. code-block:: bash

      cryptsetup open --test-passphrase --verbose "$dev"

   Type the passphrase.  The output includes ``Key slot <n> unlocked.``

You do not need to rebuild the :term:`initrd` files or restart the system.

.. _ig-disk-encryption-rescue:

Unlocking the Disk in Rescue Mode
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

If the system has a :ref:`disk recovery passphrase
<ig-disk-encryption-recovery>`, boot the installation media in rescue mode,
choose ``1) Continue``, and type the passphrase when it asks for the disk
passphrase.  Rescue mode mounts the system under :file:`/mnt/sysroot`.  Run
:command:`chroot /mnt/sysroot`, and then follow the list below from the step
"Make your changes" to the end.

Without a recovery passphrase, rescue mode cannot mount an encrypted install by
itself.  The copy of :file:`/etc/.cryptcreds` in the :term:`initrd` files in the
unencrypted :file:`/boot` partition unlocks the disk instead.  Extract it from
the rescue shell:

#. Boot the installation media in rescue mode.  At the menu, choose
   ``3) Skip to shell``, and press :kbd:`Enter` to get the shell.

#. Find the encrypted partition and the :file:`/boot` partition:

   .. code-block:: bash

      luks=$(blkid -t TYPE=crypto_LUKS -o device)
      boot=$(lsblk -lnpo NAME,FSTYPE "/dev/$(lsblk -dno PKNAME "$luks")" \
        | awk '$2 == "ext4" {print $1}')
      echo "LUKS: $luks  /boot: $boot"

   Each variable must hold exactly one device.  The default SIMP partitioning
   has one ``crypto_LUKS`` partition, and :file:`/boot` is the ``ext4``
   partition on the same disk.  The second command looks only at that disk,
   because the installation environment has ``ext4`` devices of its own, such
   as :file:`/dev/loop1` and :file:`/dev/mapper/live-rw` on EL8 and EL9.

#. Mount the :file:`/boot` partition:

   .. code-block:: bash

      mkdir -p /mnt/boot
      mount -o ro "$boot" /mnt/boot

#. Pick the newest initrd of an installed kernel, and check how it
   starts:

   .. code-block:: bash

      img=$(ls -v /mnt/boot/initramfs-*.$(arch).img | tail -n 1)
      head -c 6 "$img"; echo

   If the output is ``070701``, the image starts with an uncompressed early
   microcode archive.  This is the case on a default install of EL8, EL9 and
   EL10.  Skip that archive and extract the key from the compressed archive
   after it:

   .. code-block:: bash

      ( cpio -t > /dev/null; zcat | cpio -i --to-stdout etc/.cryptcreds ) \
        < "$img" > /tmp/cryptcreds

   For any other output, extract the key directly:

   .. code-block:: bash

      zcat "$img" | cpio -i --to-stdout etc/.cryptcreds > /tmp/cryptcreds

   :command:`cpio` prints the number of blocks it read.  :file:`/tmp/cryptcreds`
   must not be empty: check that :command:`wc -c < /tmp/cryptcreds` prints
   ``256``.  If :command:`zcat` reports ``not in gzip format``, the image is
   compressed with ``zstd``, which :program:`dracut` uses only when the
   :package:`zstd` package is installed.  Run the same command with
   :command:`zstdcat` in place of :command:`zcat`.  The EL8 and EL9
   installation media include :command:`zstdcat`, but the EL10 media do not.

#. Unlock the encrypted partition and activate its logical volumes:

   .. code-block:: bash

      cryptsetup luksOpen --key-file /tmp/cryptcreds "$luks" luks-root
      vgchange -ay

#. Add a recovery passphrase, so that next time you can choose
   ``1) Continue`` instead of following these steps:

   .. code-block:: bash

      cryptsetup luksAddKey --pbkdf pbkdf2 --key-file /tmp/cryptcreds "$luks"

   :command:`cryptsetup` asks for the new passphrase twice.  Choose one that
   meets the rules in :ref:`ig-disk-encryption-recovery`, and keep a copy in a
   secure place off the system.  Here :command:`cryptsetup` checks it only
   against the installation media's own password policy, which is weaker than
   SIMP's, so check it against those rules yourself.

   Rescue mode does not run in :term:`FIPS` mode, so without
   ``--pbkdf pbkdf2``, :command:`cryptsetup` would protect the passphrase with
   Argon2, which is not FIPS compliant.  The installer uses PBKDF2 for the same
   reason.

#. Mount the root file system and change into it:

   .. code-block:: bash

      mkdir -p /mnt/sysroot
      mount /dev/VolGroup00/RootVol /mnt/sysroot
      for fs in dev proc sys; do mount --bind /$fs /mnt/sysroot/$fs; done
      chroot /mnt/sysroot

   ``VolGroup00/RootVol`` is the root logical volume of the default SIMP
   partitioning.  Run :command:`lvs` to list the logical volumes.

#. Make your changes.  For example, to set the ``simp`` password:

   .. code-block:: bash

      passwd simp

#. If you changed any files, have the system relabel them for SELinux when it
   next boots:

   .. code-block:: bash

      touch /.autorelabel

   SELinux is not active in the :command:`chroot`, so a file written there
   gets the wrong SELinux label.  For example, :command:`passwd` leaves
   :file:`/etc/shadow` labelled ``etc_t`` instead of ``shadow_t``.  The
   relabel runs once, early in the next boot, and restarts the system.

#. Run :command:`exit` twice: once to leave the :command:`chroot`, and once
   to leave the rescue shell.  The system restarts.

:file:`/tmp/cryptcreds` is in the memory of the installation environment, and
it is gone after you restart.

Replacing the Current Password
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. NOTE::

   The underlying system uses :term:`LUKS`, so any usage outside of this
   document should refer to the :term:`LUKS` implementation that matches your
   system version.

To change the password, you will need to perform the following steps.

#. Back up the original password file

  * If something goes amiss, you're seriously going to need this

#. Get the :term:`UUID` of your partition

  * This will be in the ``/etc/crypttab`` file. You'll want the entire
    ``UUID=<uuid>`` string

#. Create the new password

  * Remember that this needs to be **exactly** what you will use. If you ever
    expect to type this at the command line, don't forget to strip your
    trailing spaces.

    .. code-block:: python

       #!/usr/bin/python

       import sys
       import random
       import string

       # The length of the new password
       length = 1024

       # What the password should consist of
       charset = string.lowercase+string.uppercase+string.digits

       passfile = open('/etc/.cryptcreds.new','w')

       passfile.write("".join(random.choice(charset) for i in range(length)))

4. Update the key

  * There is a faster way to do this in :term:`EL` 7, but this method works on
    both systems

    .. code-block:: bash

       cryptsetup luksAddKey --key-slot 1 --key-file /etc/.cryptcreds UUID=<uuid> /etc/.cryptcreds.new
       cryptsetup luksKillSlot --key-file /etc/.cryptcreds 0

       cryptsetup luksAddKey --key-slot 0 --key-file /etc/.cryptcreds.new UUID=<uuid> /etc/.cryptcreds.new
       cryptsetup luksKillSlot --key-file /etc/.cryptcreds.new 1

       # Only do this step if the previous steps succeeded!
       mv /etc/.cryptcreds.new /etc/.cryptcreds

5. Update your :term:`initrd` files

  * You want to make sure to update **all** of your :term:`initrd` files since
    you'll want to be able to boot from any kernel.

    .. code-block:: bash

       for x in `ls -d /lib/modules/*`; do
         installed_kernel=`basename $x`
         dracut -f "/boot/initramfs-${installed_kernel}.img" $installed_kernel
       done

Removing the Password File
^^^^^^^^^^^^^^^^^^^^^^^^^^

If you wish to remove the password file from your system, you will need to
perform the following steps:

#. Back up the password file!

  * If you lose this, you won't be able to get into your system after reboot

#. Using your favorite text editor, remove the `install_items` line in
   `/etc/dracut.conf` that contains the reference to `/etc/.cryptcreds`
#. Remove the `/etc/.cryptcreds` file from the system
#. Update your :term:`initrd` files

  * You want to make sure to update **all** of your :term:`initrd` files since
    you'll want to be able to boot from any kernel.

    .. code-block:: bash

       for x in `ls -d /lib/modules/*`; do
         installed_kernel=`basename $x`
         dracut -f "/boot/initramfs-${installed_kernel}.img" $installed_kernel
       done
