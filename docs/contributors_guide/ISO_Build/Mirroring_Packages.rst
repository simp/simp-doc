.. _gsg-mirroring_packages:

Mirroring Packages
==================

Getting Started
---------------

Follow the instructions in :ref:`gsg-environment_preparation` if you have not
done that yet.

.. NOTE::

   The following steps must be done on the container hosting system unless you
   have nested container capabilities in your build container.

Install OpenBolt
----------------

Install :term:`OpenBolt` as described in :ref:`gsg-environment_preparation`.
The commands below use the :program:`bolt`, :program:`bundle` and
:program:`ruby` executables that OpenBolt installs into
:file:`/opt/puppetlabs/bolt/bin`.

Create the Pulp Cloning System
------------------------------

Use OpenBolt and :github:`simp/bolt-pulp3` to set up the `pulp`_ container.
:program:`bundle` installs the Ruby gems that the cloning script needs into
:file:`vendor/bundle` in the :file:`bolt-pulp3` directory, so you don't need
root access to the OpenBolt Ruby.

.. code-block:: bash

   git clone https://github.com/simp/bolt-pulp3
   cd bolt-pulp3
   /opt/puppetlabs/bolt/bin/bolt module install --force
   /opt/puppetlabs/bolt/bin/bundle config set --local path vendor/bundle
   /opt/puppetlabs/bolt/bin/bundle install
   /opt/puppetlabs/bolt/bin/bolt plan run pulp3::in_one_container

The plan can return before Pulp is ready to take requests.  Wait until the Pulp
status API answers before you go on.  This assumes the default port,
``8080``:

.. code-block:: bash

   until curl -fs http://127.0.0.1:8080/pulp/api/v3/status/ >/dev/null; do sleep 10; done

Download the Configuration
--------------------------

The cloning script reads a configuration file from the version of
:github:`simp/simp-core` that you are going to build.  There is one for each of
EL8, EL9 and EL10, in
:file:`build/distributions/RedHat/<release>/x86_64/bolt_pulp3_config.yaml`.
Each one mirrors these repositories:

* ``epel``: packages from :term:`EPEL`
* ``openvox``: OpenVox 9 packages from ``yum.voxpupuli.org``
* ``SIMP``: the SIMP packages from ``packages.simp-project.com``
* ``BaseOS`` and ``AppStream``: packages from the RHEL installation media,
  which you import into Pulp in the next step
* ``CRB`` (EL8 only): CodeReady Builder packages, which you also import into
  Pulp

Save the file for the release that the ISO targets in the :file:`bolt-pulp3`
directory, under a name that includes the release.  The cloning script names
its output directory after the file, so each release then gets its own
directory, and mirroring a second release doesn't mix in the first release's
packages.  Set ``el_major`` to ``8``, ``9`` or ``10``:

.. code-block:: bash

   el_major=8
   config=bolt_pulp3_config-el${el_major}.yaml
   curl -fsSL -o "${config}" https://raw.githubusercontent.com/simp/simp-core/master/build/distributions/RedHat/${el_major}/x86_64/bolt_pulp3_config.yaml

To use a clone of :github:`simp/simp-core` instead, check out the tag that you
want to build and copy the file from it:

.. code-block:: bash

   cp <path/to/simp-core>/build/distributions/RedHat/${el_major}/x86_64/bolt_pulp3_config.yaml "${config}"

The commands in the rest of this guide use ``el_major`` and ``config``.  If you
open a new shell, set them again.

.. _gsg-choosing_packages:

Choose the Packages
-------------------

The configuration only lists what a SIMP server and its clients need (see
:ref:`gsg-iso-contents`).  To change what is on your ISO, edit the file before
you go on.  Each repository can have these lists:

* ``rpms``: packages to add, by name
* ``packagegroups``: IDs of package groups to add, with all of their packages
* ``modules``: module streams to add, such as ``postgresql:16``
* ``exclude_rpms``: packages to leave out, even when a package group lists them
  or another package could use them.  These are shell patterns that match a
  package's name, or its name and architecture, such as ``kernel-uek*`` or
  ``*.i686``.

Dependencies are added for you.  For example, to add the compilers from
``AppStream``:

.. code-block:: yaml

   AppStream:
     # ...
     rpms:
     - name: gcc
     - name: gcc-c++
     # ...

If you also want the installer to install a package, add it to the
``%packages`` section of the kickstart.

Import the RHEL Media
---------------------

The configuration reads ``BaseOS`` and ``AppStream`` from directories under
:file:`/allowed_imports` inside the `pulp`_ container.  The directory is named
after the volume label of the RHEL installation media that the configuration
expects:

======= ================================ ===============================
Release Installation media               Directory
======= ================================ ===============================
EL8     :file:`rhel-8.10-x86_64-dvd.iso` :file:`/allowed_imports/RHEL-8-10-0-BaseOS-x86_64`
EL9     :file:`rhel-9.8-x86_64-dvd.iso`  :file:`/allowed_imports/RHEL-9-8-0-BaseOS-x86_64`
EL10    :file:`rhel-10.3-x86_64-dvd.iso` :file:`/allowed_imports/RHEL-10-3-0-BaseOS-x86_64`
======= ================================ ===============================

Mount the installation media and copy its ``BaseOS`` and ``AppStream``
directories into the container.  The first command reads the directory name
from the configuration file.  Each command that uses it stops with an error if
it is empty:

.. code-block:: bash

   media=$(sed -n 's|^  url: file:///allowed_imports/\(.*\)/BaseOS$|\1|p' "${config:?}")
   sudo mkdir -p /mnt/rhel
   sudo mount -o loop,ro </path/to/dvd*.iso> /mnt/rhel
   podman exec pulp mkdir -p "/allowed_imports/${media:?}"
   podman cp /mnt/rhel/BaseOS "pulp:/allowed_imports/${media:?}/"
   podman cp /mnt/rhel/AppStream "pulp:/allowed_imports/${media:?}/"
   sudo umount /mnt/rhel

On EL8, the configuration also reads the CodeReady Builder packages from
:file:`/allowed_imports/codeready-builder-for-rhel-8-x86_64-rpms`.  They are
not on the installation media.  On a subscribed RHEL 8 system, download the
repository with its metadata.  :program:`dnf reposync` puts it in a directory
named after the repository ID:

.. code-block:: bash

   sudo subscription-manager repos --enable codeready-builder-for-rhel-8-x86_64-rpms
   sudo dnf reposync --repoid codeready-builder-for-rhel-8-x86_64-rpms --download-metadata

Then copy that directory to the container host, and into the container:

.. code-block:: bash

   podman cp codeready-builder-for-rhel-8-x86_64-rpms pulp:/allowed_imports/

If a directory is missing, the sync of that repository fails with an error
such as ``[Errno 2] No such file or directory:
'/allowed_imports/RHEL-9-8-0-BaseOS-x86_64/BaseOS/repodata/repomd.xml'``.
The script keeps going, and the error that it ends with may name a different
repository, so look for the :file:`/allowed_imports` line in the output.

.. NOTE::

   :file:`/allowed_imports` is part of the container, not one of its volumes.
   Stopping and starting the container keeps it, but
   ``pulp3::in_one_container::destroy`` removes it.  Import the media again
   after you recreate the container.

   :github:`simp/bolt-pulp3` has a ``post_bolt_rhel87_prep`` task that copies
   RHEL 8.7 media into the container.  Its directory names don't match any
   current configuration, so use the commands above instead.

Clone the Packages
------------------

Run the cloning script with :program:`bundle exec`, so that it uses the gems
from :file:`vendor/bundle`.  Set ``PULP_PORT`` to the port of the `pulp`_
container, which is ``8080`` unless you changed
``pulp3::server_port``.  Under :program:`bundle exec`, the script can't
look the port up by itself.

.. code-block:: bash

   export PULP_PORT=8080
   /opt/puppetlabs/bolt/bin/bundle exec /opt/puppetlabs/bolt/bin/ruby ./slim-pulp-repo-copy.rb -f "${config:?}"

.. NOTE::

   You can change the ``url`` keys in the packages YAML file if you wish to use
   alternate servers.

Troubleshooting
^^^^^^^^^^^^^^^

Repo Clone Hangs
""""""""""""""""

Occasionally, there are issues with the upstream repos that require the `pulp`_
container to be restarted.

The most common one is when the clone process hangs and continually prints that
it is in status ``Waiting``.

If this occurs:

.. code-block:: bash

   podman stop pulp
   podman start pulp
   until curl -fs http://127.0.0.1:8080/pulp/api/v3/status/ >/dev/null; do sleep 10; done
   /opt/puppetlabs/bolt/bin/bundle exec /opt/puppetlabs/bolt/bin/ruby ./slim-pulp-repo-copy.rb -f "${config:?}"

Updated YAML file
"""""""""""""""""

If you have updated your YAML file, you will need to flush and re-clone the
repositories so that you don't pull stale packages.

To do this:

.. code-block:: bash

   rm -rf output
   rm -rf _download_data # Only if the reposync has been run
   /opt/puppetlabs/bolt/bin/bolt plan run pulp3::in_one_container::destroy
   /opt/puppetlabs/bolt/bin/bolt plan run pulp3::in_one_container
   until curl -fs http://127.0.0.1:8080/pulp/api/v3/status/ >/dev/null; do sleep 10; done

Import the RHEL media into the new container as described in
`Import the RHEL Media`_, then run the cloning script again:

.. code-block:: bash

   /opt/puppetlabs/bolt/bin/bundle exec /opt/puppetlabs/bolt/bin/ruby ./slim-pulp-repo-copy.rb -f "${config:?}"

If the slim-pulp-repo-copy.rb Fails
"""""""""""""""""""""""""""""""""""

If the slim-pulp-repo-copy.rb fails for any reason, the pulp container
could be in an unknown state. To ensure that nothing from the failed
run will cause issues with future runs, do the following:

.. code-block:: bash

   /opt/puppetlabs/bolt/bin/bolt plan run pulp3::in_one_container::destroy
   /opt/puppetlabs/bolt/bin/bolt plan run pulp3::in_one_container
   until curl -fs http://127.0.0.1:8080/pulp/api/v3/status/ >/dev/null; do sleep 10; done

This will ensure that the container is removed and recreated in a fresh
state.  Import the RHEL media again, as described in `Import the RHEL Media`_.

Copy the Repo Contents
----------------------

Once the clone process has completed, you need to copy the cloned packages out
of the repository for use in the rest of the build process.

To do so:

.. code-block:: bash

   cd output
   ./_slim_repos.bolt-pulp3-config-el${el_major:?}.reposync.sh

The packages are in :file:`_download_path/bolt-pulp3-config-el{N}`, where
:file:`{N}` is the release.

.. _gsg-copy_packages_into_build_container:

Copy the Packages Into the Build Container
------------------------------------------

You now need to copy the files into the build container for use during the build
process.

.. code-block:: bash

   podman exec "simp_build_el${el_major:?}" rm -rf /tmp/_download_path
   podman exec "simp_build_el${el_major:?}" mkdir -p /tmp/_download_path
   podman cp "_download_path/bolt-pulp3-config-el${el_major:?}" "simp_build_el${el_major:?}:/tmp/_download_path/"
   podman exec -it "simp_build_el${el_major:?}" chown -R build_user:build_user /tmp/_download_path

Copy only the release that you are building.  The first command removes any
packages that an earlier copy left in :file:`/tmp/_download_path`, so that they
don't mix with the new copy.  The commands also work on a new container, and
when you copy the same release again.

(Optional) Cleanup
------------------

When you are done with the `pulp`_ container, you may want to reclaim the space
on your system.

To do this, run the following:

.. code-block:: bash

   cd bolt-pulp3
   /opt/puppetlabs/bolt/bin/bolt plan run pulp3::in_one_container::destroy

.. _`pulp`: https://pulpproject.org
