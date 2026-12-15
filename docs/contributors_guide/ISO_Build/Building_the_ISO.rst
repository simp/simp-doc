.. _gsg-building_simp_from_source:

Building SIMP From Source
=========================

Getting Started
---------------

Please have your environment prepared as specified by
:ref:`gsg-environment_preparation` and have the necessary packages mirrored in
accordance with :ref:`gsg-mirroring_packages` before continuing.

All of the following items assume that you are running as ``build_user`` in the
build container from :ref:`gsg-environment_preparation`.  The examples use EL8.
To build an EL9 ISO, use the EL9 build container and change ``8`` to ``9`` in
the paths and commands.

.. WARNING::

   You can't build an EL10 ISO yet.  :github:`simp/simp-core` has an EL10
   :file:`release_mappings.yaml` and mirroring configuration, but EL10
   installation media have no :file:`isolinux` or :file:`efiboot.img` for
   :github:`simp/rubygem-simp-rake-helpers` to boot the ISO from.  See
   `simp-rake-helpers#287`_.

Download the RHEL installation media:

  * Refer to :file:`release_mappings.yaml` to determine the distribution ISO
    compatible with the version of SIMP you want to build.
    :file:`release_mappings.yaml` is maintained the :github:`simp/simp-core`
    repository in the :file:`build/distributions/<distribution>/<release>/<arch>`
    directory.

Updating release_mappings.yaml
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

It is very possible the versions outlined in the `release_mappings.yaml` are out of date,
as such you may need to download a newer version of the installation media and create a new
section inside of the file. You can either modify one of the existing release versions or
create an entirely new one to house the information for the new iso. We recommend simply copying
one of the existing releases, renaming it, and modifying the iso section as necessary.

The size of the iso can be obtained with:

.. code-block:: bash

   ls -la </path/to/dvd*.iso>

The checksum can be obtained with:

.. code-block:: bash

   sha256sum </path/to/dvd*.iso>

After obtaining the information necessary, ensure that the iso name is correct, modify the
build command to have the correct iso name and release version, and ensure that the OS version is correct.

.. NOTE::

   The build process is handled by :github:`simp/rubygem-simp-rake-helpers`. If you
   discover issues, that is where you will want to look for answers.

Generating The ISO
------------------

Repository Setup
^^^^^^^^^^^^^^^^

The build container already has a clone of :github:`simp/simp-core` in
:file:`/home/build_user/simp-core`:

.. code-block:: bash

   cd ~/simp-core

Check out your desired branch of SIMP:

* To check out a stable SIMP release, check out its tag (*Recommended*).
  List the tags with :command:`git tag`:

.. code-block:: bash

   git fetch --tags
   git tag

* To check out an unstable SIMP release, check out the latest ``master``:

.. code-block:: bash

   git checkout master

Update the build tools and dependencies, such as
:github:`simp/rubygem-simp-rake-helpers`.  The build image has a
:file:`Gemfile.lock` from when the image was built, and
:command:`bundle install` keeps the versions that it locks.
:command:`bundle update` installs the newest versions that the
:file:`Gemfile` of the version you checked out allows:

.. code-block:: bash

   bundle update

Pulling a current build image, as described in
:ref:`gsg-environment_preparation`, also gets you current build tools.  The
images are rebuilt every week, so build tools released since the last image
still need :command:`bundle update`.

Make an ``ISO`` directory, and copy in the RHEL installation media:

.. code-block:: bash

   mkdir ISO
   cp </path/to/dvd*.iso> ISO

ISO Setup
^^^^^^^^^

Next, you need to prepare your local packages for inclusion in the final ISO.
This example builds EL8.

Change to the target distribution directory:

.. code-block:: bash

   cd build/distributions/RedHat/8/x86_64

You will see the :file:`DVD` directory.  Create the :file:`yum_data` directory
if it isn't there yet.

Boot and Kickstart Customization (Optional)
"""""""""""""""""""""""""""""""""""""""""""

The :file:`DVD` directory holds information that is used to provide ISO boot
options in both :term:`UEFI` and :term:`BIOS` boot modes. It also contains a
:file:`ks` directory that is used as the automated :term:`kickstart` for
hands-off provisioning of the initial server.

Package Customization
"""""""""""""""""""""

The :file:`yum_data` directory is where you will modify the settings to include
your own packages in the ISO.

Change to the :file:`yum_data` directory:

.. code-block:: bash

   mkdir -p yum_data/reposync
   cd yum_data

The :file:`reposync` directory holds the repositories for the ISO. Any YUM repository placed into
this directory will be copied onto the final ISO using the following rules:

1. If the :file:`reposync` directory has the exact same name as a directory already on the ISO

   * Remove the ISO directory and copy in the :file:`reposync` directory

2. Otherwise

   * Add the :file:`reposync` directory as a subdirectory of :file:`SimpRepos`

For example, if the original ISO has the following directory structure:

.. code-block::

   /BaseOS
   /AppStream

And the :file:`reposync` directory contains the following repositories:

.. code-block::

   /BaseOS
   /appstream
   /SimpRepos/puppet

The resulting ISO will contain the following:

.. code-block::

   /BaseOS (the reposync version)
   /AppStream (the ISO version)
   /SimpRepos/appstream (case matters)
   /SimpRepos/puppet

Add the Repositories from Pulp
""""""""""""""""""""""""""""""

You can now add the repositories that you mirrored in
:ref:`gsg-mirroring_packages` to the :file:`reposync` directory.

.. NOTE::

   Check the kickstart files in the :file:`DVD` directory to see what
   repositories will be used by default.

The packages are in :file:`/tmp/_download_path/bolt-pulp3-config-el{N}` in the
build container, where :file:`{N}` is the release.  Move ``BaseOS`` and
``AppStream`` into :file:`reposync`, and the other repositories into
:file:`reposync/SimpRepos`:

.. code-block:: bash

   src=/tmp/_download_path/bolt-pulp3-config-el$(rpm -E %rhel)
   [ -d "${src}" ] || echo "ERROR: ${src} not found; copy the packages first" >&2
   mkdir -p reposync/SimpRepos
   for repo in "${src}"/*; do
     [ -e "${repo}" ] || continue
     case "${repo##*/}" in
       BaseOS|AppStream) dest=reposync ;;
       *)                dest=reposync/SimpRepos ;;
     esac
     rm -rf "${dest:?}/${repo##*/}"
     mv "${repo}" "${dest}/"
   done

The :file:`reposync/SimpRepos` directory now holds the ``epel``, ``openvox``
and ``SIMP`` repositories, and ``CRB`` on EL8.  These are the names that the
:file:`DVD/ks/dvd/auto.cfg` kickstart expects, so don't rename them.

Each repository replaces any copy of it already in :file:`reposync`, including
changes you made to it under :ref:`gsg-iso-modifying_repos`.  The :command:`mv`
command empties the source directory in the build container, so running the
commands again changes nothing.  To fill :file:`reposync` with new packages,
for example after you mirror again, repeat
:ref:`gsg-copy_packages_into_build_container` first.

.. _gsg-iso-modifying_repos:

Modifying the Repositories (Optional)
"""""""""""""""""""""""""""""""""""""

At this point, you may perform the following actions:

1. Add your own additional repositories
2. Update repositories that do **not** have groups or modules present

   * Repos with groups will contain a :file:`*-comps.xml` file in the
     :file:`repodata` directory
   * Repos with modules will contain a :file:`*-modules.yaml` file in the
     :file:`repodata` directory

Verify the Upstream Vendor Repositories
"""""""""""""""""""""""""""""""""""""""

The SIMP component build process first attempts to use an upstream YUM
repository to pull down a matching build artifact. Failing that, a local copy is
built for packaging. This copy is **authoritative** and will override anything
from :file:`reposync`.

The optional :file:`repos/` directory under :file:`yum_data/` holds a selection of
repositories that will be used for fetching upstream SIMP RPMs from the official
sources. These files should be regular :term:`YUM` repository configuration files.

Once downloaded, non-SIMP files will be housed in a :file:`packages` directory
and the :file:`packages.yaml` file will be updated to reflect the download
source for auditing purposes. If you need to re-download the files, simply erase
the :file:`packages` and :file:`packages.yaml` files.

Build the ISO
^^^^^^^^^^^^^

You are now ready to build the ISO!

To do so, run the following, substituting ``<release_version>`` with the
release number defined in :file:`release_mappings.yaml`:

.. code-block:: bash

   cd </path/to>/simp-core
   SIMP_BUILD_prompt=yes \
   SIMP_BUILD_reposync_only=yes \
   SIMP_BUILD_distro=RedHat,8,x86_64 \
   bundle exec rake build:auto[$PWD/ISO,<release_version>]

Once the process completes, you should have a bootable SIMP ISO, in:
:file:`build/distributions/<OS>/<rel>/<arch>/SIMP_ISO/`

To copy it out of the container, run this on the container host:

.. code-block:: bash

   podman cp simp_build_el8:/home/build_user/simp-core/build/distributions/RedHat/8/x86_64/SIMP_ISO .

Rebuilding the ISO
""""""""""""""""""

If the ISO build fails for any reason or you simply want to re-build the ISO because you've made a change
you need to run the following commands to clean up the previous run:

.. code-block:: bash

   rm -rf build/distributions/RedHat/8/x86_64/DVD_Overlay
   rm -rf build/distributions/RedHat/8/x86_64/SIMP*

After running these commands the ISO build can be safely re-run.

Other Build Directories of Note
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

The following directories exist at the same level as :file:`SIMP_ISO/` and may
be of use:

* :file:`DVD_Overlay`

  * The SIMP product RPMs and artifacts as a ``tar`` file. This is extracted
    into the ISO after all other modifications have occurred.

* :file:`SIMP_ISO_STAGING`

  * The 'staging' directory for the ISO. This is essentially the final ISO in
    'unpacked' form and a useful place to look if you think something is
    missing or incorrect.


After You Build
---------------

You may have noticed that a development GPG key has been generated for the
build.

This key is only valid for one week from generation and has been specifically
generated for packages compiled specifically for your ISO build. If all of your
packages were downloaded via Pulp, then there should be no packages on your ISO
that need the development GPG key.

Doing this allows you to have a validly signed set of RPMs while reducing the
risk that you will have invalid RPMs distributed around your infrastructure.

.. NOTE::

   If you need to build and sign your RPMs with your own key, you can certainly
   do so using the ``rpm --resign`` command.

The new development key will be placed at the root of your ISO and will be
called ``RPM-GPG-KEY-SIMP_dev``. This key can be added to your clients, or
served via a web server, if you need to install from a centralized :term:`yum`
repository.

Please see the `Red Hat Guide to Configuring Yum and Yum Repositories`_ for
additional information.

.. _Red Hat Guide to Configuring Yum and Yum Repositories: https://access.redhat.com/documentation/en-us/red_hat_enterprise_linux/8/html/8.3_release_notes/distribution-of-content-in-rhel-8#package_management_with_yum_dnf
.. _simp-rake-helpers#287: https://github.com/simp/rubygem-simp-rake-helpers/issues/287
