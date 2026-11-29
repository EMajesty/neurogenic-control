import importlib.util,pathlib,unittest
P=pathlib.Path(__file__).parents[1]/'tools/neurogenic_production_smoke.py';S=importlib.util.spec_from_file_location('smoke',P);m=importlib.util.module_from_spec(S);S.loader.exec_module(m)
class SmokeTests(unittest.TestCase):
 def test_fragmentation_and_concatenation(self):
  a=m.encode(m.HELLO,1,b'\1\4');b=m.encode(m.CAPABILITIES,2)
  d=m.Decoder()
  for byte in a:d.feed(bytes((byte,)))
  self.assertEqual(d.pop(),(m.HELLO,1,b'\1\4'));d.feed(b+b);self.assertEqual(d.pop()[0],m.CAPABILITIES);self.assertEqual(d.pop()[0],m.CAPABILITIES)
 def test_crc_and_bounds(self):
  raw=bytearray(m.encode(m.HELLO,1,b'\1\4'));raw[-1]^=1;d=m.Decoder();d.feed(raw);self.assertIsNone(d.pop());self.assertEqual(d.invalid,1)
  with self.assertRaises(ValueError):m.encode(1,1,b'x'*257)
if __name__=='__main__':unittest.main()
