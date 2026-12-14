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
