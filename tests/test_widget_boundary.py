import subprocess
import unittest
from unittest.mock import patch
from check_widget_boundary import check

class BoundaryTests(unittest.TestCase):
    def audit(self, symbols):
        with patch('check_widget_boundary.subprocess.run', return_value=subprocess.CompletedProcess([], 0, symbols)):
            check('fixture.a', 'nm')

    def test_coff(self):
        output = (
            "File Type: LIBRARY\nCOFF SYMBOL TABLE\n"
            "000 00000000 SECT1 notype External | desk_button_draw\n"
            "001 00000000 UNDEF notype External | __imp_memcpy\n"
        )
        def run(text):
            result = subprocess.CompletedProcess([], 0, text)
            with patch('check_widget_boundary.subprocess.run', return_value=result):
                check('fixture.lib', 'nm', 'dumpbin')

        run(output)
        with self.assertRaisesRegex(ValueError, '__imp_malloc'):
            run(output + '002 00000000 UNDEF notype External | __imp_malloc\n')
        with self.assertRaises(ValueError):
            run('invalid')

    def test_elf_helpers(self):
        self.audit('desk_button_draw T 0 1\ndesk_fill U\nmemcpy U\n')

    def test_fortified_copy_helper(self):
        self.audit('desk_button_draw T 0 1\n__stpcpy_chk U\n')
        with self.assertRaisesRegex(ValueError, '__stpcpy_unapproved'):
            self.audit('desk_button_draw T 0 1\n__stpcpy_unapproved U\n')

    def test_macho_helpers(self):
        self.audit('_desk_button_draw T 0 1\n_desk_fill U\n_memcpy U\n___bzero U\n____chkstk_darwin U\n')

    def test_macho_os_call_rejected(self):
        with self.assertRaisesRegex(ValueError, 'srv_write'):
            self.audit('_desk_button_draw T 0 1\n_srv_write U\n')

    def test_elf_os_call_rejected(self):
        with self.assertRaisesRegex(ValueError, 'malloc'):
            self.audit('desk_button_draw T 0 1\nmalloc U\n')

if __name__ == '__main__':
    unittest.main()
