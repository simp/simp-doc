Automated Central Management / Application / Verification
---------------------------------------------------------

The SIMP Compliance Engine supplies the settings of the enforced compliance
profiles to Puppet through Hiera.  Each time Puppet runs on a client, it
compares the system with those settings and corrects any managed setting that
differs.  Values that an administrator sets in Hiera override the profiles.

References: :ref:`CM-7 (1)`
