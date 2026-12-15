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

An ``install_items`` line in the :program:`dracut` configuration makes sure
that the :term:`initrd` of every kernel installed later includes the key file
too.  Where it is depends on how the system was installed:

* The kickstart files on the installation media, :file:`ks/dvd/auto.cfg` and
  :file:`ks/dvd/min.cfg`, add it to :file:`/etc/dracut.conf`.
* The kickstart files that a SIMP server provides to kickstart other systems,
  :file:`simp_server_x86_64.cfg` and :file:`pupclient_x86_64.cfg`, write it to
  :file:`/etc/dracut.conf.d/simp-cryptcreds.conf`.

.. WARNING::

   The ``/etc/.cryptcreds`` file **is** encrypted when the system is off.
   However, a copy is in the unencrypted :term:`initrd` files in ``/boot`` and
   should not be considered secure from physical access to the raw disk image.

.. NOTE::

   Please be aware that **all** characters in the ``/etc/.cryptcreds`` file are
   part of the password. The lack of a trailing newline is **very** important.

.. _ig-disk-encryption-rescue:

Unlocking the Disk in Rescue Mode
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Rescue mode on the installation media cannot mount an encrypted install by
itself.  If you choose ``1) Continue``, it asks for the disk passphrase.  The
installer generated that passphrase, a random string of 256 characters, and
never showed it, so you cannot type it.
`simp/simp-core#1068 <https://github.com/simp/simp-core/issues/1068>`__ tracks
this.

The copy of :file:`/etc/.cryptcreds` in the :term:`initrd` files in the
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

This procedure replaces the key in :file:`/etc/.cryptcreds` with a new random
key, and removes the old key from the disk.  The system still unlocks the disk
at boot without a prompt.  Run the commands as ``root``.

#. Copy :file:`/etc/.cryptcreds` to removable media or another secure place
   off the system.  If something goes wrong before the last step, it is the
   only key that unlocks the disk.

#. Find the encrypted device in :file:`/etc/crypttab`:

   .. code-block:: bash

      dev=$(awk '$3 == "/etc/.cryptcreds" {print $2}' /etc/crypttab)
      echo "$dev"

   The output must be a single ``UUID=<uuid>``.  The default SIMP partitioning
   has one encrypted partition.

#. Check that the current key file unlocks the device:

   .. code-block:: bash

      cryptsetup open --test-passphrase --verbose --key-file /etc/.cryptcreds "$dev"

   The output names the key slot that holds the key, for example
   ``Key slot 0 unlocked.``  :command:`cryptsetup luksDump "$dev"` lists all
   the key slots in use.

#. Create the new key file:

   .. code-block:: bash

      (umask 077; LC_ALL=C tr -dc '[:alnum:]' < /dev/urandom | head -c 256 > /etc/.cryptcreds.new)

   Every byte in the file is part of the key, so it must not end with a
   newline.  This command writes 256 random letters and digits with no newline,
   the same kind of key that the installer creates.  The key is printable, so
   you can paste it at a passphrase prompt if you ever need to.

#. Replace the old key with the new one:

   .. code-block:: bash

      cryptsetup luksChangeKey --key-file /etc/.cryptcreds "$dev" /etc/.cryptcreds.new

   :command:`cryptsetup` adds the new key and removes the old one in one
   step.  You do not need to know which key slot holds the old key.

#. Check that the new key unlocks the device, and that the old one no longer
   does:

   .. code-block:: bash

      cryptsetup open --test-passphrase --verbose --key-file /etc/.cryptcreds.new "$dev"
      cryptsetup open --test-passphrase --verbose --key-file /etc/.cryptcreds "$dev"

   The first command prints ``Key slot <n> unlocked.``  The second prints
   ``No key available with this passphrase.``  Do not go on until both do.

#. Put the new key file in place:

   .. code-block:: bash

      mv -f /etc/.cryptcreds.new /etc/.cryptcreds
      chmod 0400 /etc/.cryptcreds

#. Rebuild the :term:`initrd` of every installed kernel, so that any of them
   can unlock the disk:

   .. code-block:: bash

      dracut -f --regenerate-all

#. Check that the :term:`initrd` of the running kernel holds the new key:

   .. code-block:: bash

      lsinitrd -f etc/.cryptcreds "/boot/initramfs-$(uname -r).img" | cmp - /etc/.cryptcreds && echo OK

   The output is ``OK``.

#. Restart the system.  It unlocks the disk without asking for a passphrase.

Copies of the old key no longer unlock the disk.  That includes your backup,
and any :term:`initrd` that :command:`dracut --regenerate-all` did not
rebuild, such as the ``kdump`` one.

Removing the Password File
^^^^^^^^^^^^^^^^^^^^^^^^^^

This procedure removes the key file from the system and from the disk, so the
system asks for a passphrase at the console every time it boots.  Run the
commands as ``root``.

#. Find the encrypted device in :file:`/etc/crypttab`:

   .. code-block:: bash

      dev=$(awk '$3 == "/etc/.cryptcreds" {print $2}' /etc/crypttab)
      echo "$dev"

   The output must be a single ``UUID=<uuid>``.

#. Add the passphrase that you will type at boot:

   .. code-block:: bash

      cryptsetup luksAddKey --key-file /etc/.cryptcreds "$dev"

   :command:`cryptsetup` asks for the new passphrase twice.  The installer's
   key is 256 random characters, so without a passphrase of your own you could
   not unlock the disk once the key file is gone.

   The passphrase has to meet the password policy in
   :file:`/etc/security/pwquality.conf`, which the SIMP kickstart files set.
   If it does not, :command:`cryptsetup` prints ``Password quality check
   failed`` and the reason, and adds nothing.  Run the command again with a
   passphrase that meets the policy.

#. Check that your passphrase unlocks the device:

   .. code-block:: bash

      cryptsetup open --test-passphrase --verbose "$dev"

   Type the passphrase.  The output is ``Key slot <n> unlocked.``  Do not go
   on until it is.

#. Remove the key file's key from the disk:

   .. code-block:: bash

      cryptsetup luksRemoveKey "$dev" /etc/.cryptcreds

   Copies of the key file remain in the :term:`initrd` files in the
   unencrypted :file:`/boot` partition, and in any backup.  After this step,
   they no longer unlock the disk.

#. Find the :program:`dracut` configuration that adds the key file to the
   :term:`initrd`:

   .. code-block:: bash

      grep -rl cryptcreds /etc/dracut.conf /etc/dracut.conf.d

   Depending on how the system was installed, the output is
   :file:`/etc/dracut.conf.d/simp-cryptcreds.conf` or :file:`/etc/dracut.conf`.

   * Delete :file:`/etc/dracut.conf.d/simp-cryptcreds.conf`, which holds
     nothing else:

     .. code-block:: bash

        rm -f /etc/dracut.conf.d/simp-cryptcreds.conf

   * Remove the line from :file:`/etc/dracut.conf`:

     .. code-block:: bash

        sed -i '/install_items.*\/etc\/\.cryptcreds/d' /etc/dracut.conf

   Run the :command:`grep` command again.  It prints nothing.

#. Change the key file in the device's :file:`/etc/crypttab` entry to
   ``none``, so that the system asks for the passphrase at boot:

   .. code-block:: bash

      sed -i 's|^\(\S\+\s\+UUID=\S\+\s\+\)/etc/\.cryptcreds\b|\1none|' /etc/crypttab
      cat /etc/crypttab

   The third field of the entry is now ``none``.

#. Delete the key file:

   .. code-block:: bash

      rm -f /etc/.cryptcreds

#. Rebuild the :term:`initrd` of every installed kernel:

   .. code-block:: bash

      dracut -f --regenerate-all

#. If the ``kdump`` service is enabled, rebuild its :term:`initrd` too:

   .. code-block:: bash

      systemctl is-enabled kdump && kdumpctl rebuild

   :command:`kdumpctl` builds :file:`/boot/initramfs-<version>kdump.img` with
   the same :program:`dracut` configuration, so it holds a copy of the key
   file too.  :command:`dracut --regenerate-all` does not rebuild it.  The
   ``kdump`` service loads the new :term:`initrd` when the system restarts.

#. Check that no :term:`initrd` holds the key file any more:

   .. code-block:: bash

      for img in /boot/initramfs-*.img; do
        lsinitrd "$img" | grep -q cryptcreds && echo "$img"
      done

   The output is empty.

#. Restart the system.  It stops at the console and asks for the passphrase
   of the disk.
