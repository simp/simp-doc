.. _ig-disk-encryption:

Disk Encryption
---------------

The default installation encrypts the disk.  On the SIMP :term:`ISO`, the
default boot entry encrypts it, and so does every entry that passes the
``simp_disk_crypt`` option to the installer.  Which entries those are depends
on the boot menu:

* UEFI, on every release, and BIOS on EL10: the entries whose title mentions
  disk encryption.  The default entry is the first one,
  ``SIMP, FIPS enabled, STIG partitioning, disk encrypted``.
* BIOS on EL8 and EL9: the ``simp``, ``simp-nofips``, ``linux-min`` and
  ``linux-min-nofips`` entries.  The default entry is ``simp``.  The
  ``-nocrypt`` and ``-prompt`` entries do not encrypt the disk.

A network (PXE) install encrypts the disk when its boot entry passes
``simp_disk_crypt``.

.. WARNING::

   The system unlocks the disk **automatically** at boot, because a copy of
   the key is in the unencrypted :term:`initrd` files.  Anyone who has the
   disk can read the key and unlock it.  To protect the data on a lost or
   stolen disk, follow :ref:`ig-disk-encryption-passphrase`.

What the Installer Sets Up
^^^^^^^^^^^^^^^^^^^^^^^^^^

* One :term:`LUKS` partition holds everything except :file:`/boot`, and
  :file:`/boot/efi` on a UEFI system.  :file:`/boot` is not encrypted, because
  the system has to read the kernel and :term:`initrd` from it before it can
  unlock the disk.
* The key is the file :file:`/etc/.cryptcreds`: 256 random characters.
  :file:`/etc/crypttab` names it as the key for the encrypted partition.
* :program:`dracut` copies the key into every :term:`initrd` it builds, so
  that every installed kernel, including one installed later, can unlock the
  disk.  That includes the :program:`kdump` and rescue images.  The line that
  tells it to is ``install_items+=" /etc/.cryptcreds "``.  An ISO install adds
  that line to :file:`/etc/dracut.conf`.  A network install writes it to
  :file:`/etc/dracut.conf.d/simp-cryptcreds.conf`.

.. NOTE::

   **Every** character in :file:`/etc/.cryptcreds` is part of the key.  The
   file must not end with a newline.

.. _ig-disk-encryption-passphrase:

Requiring a Passphrase at Boot
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

These steps replace the key file with a passphrase that someone types at the
console at every boot.  Then the :term:`initrd` holds no key, and a lost or
stolen disk stays locked.  Do this after the installation, before the system
holds data that needs protecting.

The system no longer restarts unattended: every boot waits at the console,
or a remote console, for the passphrase.

#. Add the passphrase, and check that it unlocks the disk:

   .. code-block:: bash

      DEV=$(awk '$3 == "/etc/.cryptcreds" {print $2; exit}' /etc/crypttab)
      [ -n "$DEV" ] &&
      cryptsetup luksAddKey --key-file /etc/.cryptcreds "$DEV" &&
      cryptsetup open --test-passphrase "$DEV" && echo OK

   ``DEV`` is the encrypted partition whose key is :file:`/etc/.cryptcreds`.
   If it is empty, this system does not unlock with the key file, and these
   steps do not apply.
   :command:`cryptsetup luksAddKey` asks for the new passphrase twice.
   :command:`cryptsetup open --test-passphrase` asks for it once more, and
   checks it without unlocking anything.  Go on only if it prints ``OK``.

#. Remove the key from the disk header, stop :program:`dracut` from copying
   it, point :file:`/etc/crypttab` at no key file, delete the key file, and
   rebuild every :term:`initrd`:

   .. code-block:: bash

      [ -n "$DEV" ] &&
      cryptsetup luksRemoveKey "$DEV" /etc/.cryptcreds &&
      grep -ls cryptcreds /etc/dracut.conf /etc/dracut.conf.d/*.conf |
        xargs -r sed -i '/install_items.*cryptcreds/d' &&
      awk '$3 == "/etc/.cryptcreds" {$3 = "none"} 1' /etc/crypttab > /etc/crypttab.new &&
      cat /etc/crypttab.new > /etc/crypttab &&
      rm -f /etc/.cryptcreds /etc/crypttab.new /boot/initramfs-*kdump.img &&
      dracut -f --regenerate-all &&
      if ls /boot/initramfs-0-rescue-*.img > /dev/null 2>&1; then
        rm -f /boot/vmlinuz-0-rescue-* /boot/initramfs-0-rescue-*.img &&
        kernel-install add "$(uname -r)" "/lib/modules/$(uname -r)/vmlinuz"
      fi &&
      { ! systemctl -q is-active kdump || kdumpctl restart; } &&
      echo DONE

   Run this in the same shell as the first step, because it uses ``$DEV``.
   Each command runs only if the one before it worked.  Go on only if it
   prints ``DONE``.  If it stops early, fix the error, and run the rest of the
   commands from the one that failed.

   With ``none`` in :file:`/etc/crypttab`, the system asks for the
   passphrase without first logging that the key file is missing.
   :command:`dracut --regenerate-all` rebuilds the :term:`initrd` of every
   installed kernel.  The rescue image is rebuilt by deleting it and
   running :command:`kernel-install`, and :command:`kdumpctl restart`
   rebuilds the :program:`kdump` image if :program:`kdump` is running.

#. Check that no :term:`initrd` holds the key, and that
   :file:`/etc/crypttab` no longer names it:

   .. code-block:: bash

      for img in /boot/initramfs-*.img; do
        echo "$img: $(lsinitrd "$img" | grep -c cryptcreds)"
      done
      grep -c cryptcreds /etc/crypttab

   Every line must end in ``0``.

#. Restart the system, and type the passphrase when the console asks for it.

.. _ig-disk-encryption-replace-key:

Replacing the Key File
^^^^^^^^^^^^^^^^^^^^^^

These steps replace the key with a new random one, and keep automatic
unlocking.  Use them to retire a key that may have been copied, for example
after a disk image was cloned.  The new key is in the :term:`initrd` files,
just like the old one, so a stolen disk is no safer than before.

These steps are an alternative to :ref:`ig-disk-encryption-passphrase`, not
a follow-up.  They work only on a system that still unlocks with
:file:`/etc/.cryptcreds`.  After you switch to a passphrase, change it with
:command:`cryptsetup luksChangeKey` instead.

#. Make a new key, swap it for the old one in the disk header, and check
   that it unlocks the disk:

   .. code-block:: bash

      DEV=$(awk '$3 == "/etc/.cryptcreds" {print $2; exit}' /etc/crypttab)
      [ -n "$DEV" ] &&
      ( umask 077
        tr -dc 'A-Za-z0-9' < /dev/urandom | head -c 1024 > /etc/.cryptcreds.new ) &&
      cryptsetup luksChangeKey --key-file /etc/.cryptcreds "$DEV" /etc/.cryptcreds.new &&
      cryptsetup open --test-passphrase --key-file /etc/.cryptcreds.new "$DEV" && echo OK

   Go on only if it prints ``OK``.  :command:`cryptsetup luksChangeKey`
   replaces the old key in its key slot, so the old key no longer unlocks the
   disk.

#. Put the new key in place, and rebuild every :term:`initrd`:

   .. code-block:: bash

      mv -f /etc/.cryptcreds.new /etc/.cryptcreds &&
      chmod 0400 /etc/.cryptcreds &&
      rm -f /boot/initramfs-*kdump.img &&
      dracut -f --regenerate-all &&
      if ls /boot/initramfs-0-rescue-*.img > /dev/null 2>&1; then
        rm -f /boot/vmlinuz-0-rescue-* /boot/initramfs-0-rescue-*.img &&
        kernel-install add "$(uname -r)" "/lib/modules/$(uname -r)/vmlinuz"
      fi &&
      { ! systemctl -q is-active kdump || kdumpctl restart; } &&
      echo DONE

   Go on only if it prints ``DONE``.  These commands rebuild the same images
   as in :ref:`ig-disk-encryption-passphrase`, so that each one holds the new
   key.

   Do not restart the system before this step finishes: until then, the
   :term:`initrd` files hold the old key, which no longer unlocks the disk.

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
