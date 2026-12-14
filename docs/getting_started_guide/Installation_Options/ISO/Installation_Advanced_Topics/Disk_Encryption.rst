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

Rescue mode on the installation media asks for the disk passphrase before it
mounts the installed system.  The installer generated that passphrase, a
random string of 256 characters, and never showed it, so you cannot type it.
The copy of :file:`/etc/.cryptcreds` in the :term:`initrd` files in the
unencrypted :file:`/boot` partition unlocks the disk instead.  Extract it from
the rescue shell:

#. Boot the installation media in rescue mode.  When rescue mode offers to
   find and mount the installed system, choose ``3) Skip to shell``.

#. List the partitions:

   .. code-block:: bash

      lsblk -f

   The encrypted partition has the ``FSTYPE`` ``crypto_LUKS``.  The
   :file:`/boot` partition is the ``ext4`` partition on the same disk.

#. Mount the :file:`/boot` partition.  Replace ``/dev/sda2`` with the
   :file:`/boot` partition from the :command:`lsblk` output:

   .. code-block:: bash

      mkdir -p /mnt/boot
      mount -o ro /dev/sda2 /mnt/boot

#. Pick the newest initrd of an installed kernel, and check how it
   starts:

   .. code-block:: bash

      img=$(ls -v /mnt/boot/initramfs-*.$(arch).img | tail -n 1)
      head -c 6 "$img"; echo

   If the output is ``070701``, the image starts with an uncompressed early
   microcode archive.  Skip that archive and extract the key from the
   compressed archive after it:

   .. code-block:: bash

      ( cpio -t > /dev/null; zcat | cpio -i --to-stdout etc/.cryptcreds ) \
        < "$img" > /tmp/cryptcreds

   For any other output, extract the key directly:

   .. code-block:: bash

      zcat "$img" | cpio -i --to-stdout etc/.cryptcreds > /tmp/cryptcreds

   :file:`/tmp/cryptcreds` must not be empty.  If :command:`zcat` reports
   ``not in gzip format``, the image is compressed with ``zstd``.  Run the
   same command with :command:`zstdcat` in place of :command:`zcat`.  The EL8
   and EL9 installation media include :command:`zstdcat`, but the EL10 media
   do not.

#. Unlock the encrypted partition and activate its logical volumes.  Replace
   ``/dev/sda3`` with the ``crypto_LUKS`` partition:

   .. code-block:: bash

      cryptsetup luksOpen --key-file /tmp/cryptcreds /dev/sda3 luks-root
      vgchange -ay

#. Mount the root file system and change into it:

   .. code-block:: bash

      mkdir -p /mnt/sysroot
      mount /dev/VolGroup00/RootVol /mnt/sysroot
      for fs in dev proc sys; do mount --bind /$fs /mnt/sysroot/$fs; done
      chroot /mnt/sysroot

   ``VolGroup00/RootVol`` is the root logical volume of the default SIMP
   partitioning.  Run :command:`lvs` to list the logical volumes.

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
