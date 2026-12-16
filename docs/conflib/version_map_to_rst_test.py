import unittest

from .release_mapping import version_map_to_rst


def version_map(*simp_releases):
  """ A version map in which each ISO is named after its SIMP release """
  return {
    simp_release: {
      'RedHat 9.8': {'isos': [{'name': simp_release + '.iso', 'checksum': 'abc123'}]}
    } for simp_release in simp_releases
  }


class TestVersionMapToRst(unittest.TestCase):
  """ Choice of release_mappings.yaml entry; no network needed """

  def test_exact_version_wins(self):
    rst = version_map_to_rst('7.0.0-1', ['7.0.X', '7.X'], version_map('7.X', '7.0.X', '7.0.0-1'))
    self.assertIn('**SIMP 7.0.0-1**', rst)

  def test_most_specific_family_wins(self):
    rst = version_map_to_rst('7.0.0-1', ['7.0.X', '7.X'], version_map('7.X', '7.0.X'))
    self.assertIn('**SIMP 7.0.X**', rst)
    self.assertNotIn('7.X.iso', rst)

  def test_match_before_the_last_candidate(self):
    rst = version_map_to_rst('7.0.0-1', ['7.0.X', '7.X'], version_map('7.0.X'))
    self.assertIn('**SIMP 7.0.X**', rst)

  def test_prerelease_uses_its_family(self):
    rst = version_map_to_rst('7.0.0~alpha.3-1', ['7.0.X', '7.X'], version_map('6.X', '7.X'))
    self.assertIn('**SIMP 7.X**', rst)

  def test_no_match(self):
    rst = version_map_to_rst('8.0.0-1', ['8.0.X', '8.X'], version_map('7.X'))
    self.assertIn('No SIMP Mapping Data Found for "8.0.0-1"', rst)


if __name__ == '__main__':
  unittest.main()
