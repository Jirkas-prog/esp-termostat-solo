"""Offline checks of the OTA client's preservation rules; never contacts a device."""
import copy
import importlib.util
import json
from pathlib import Path
import unittest

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('ota', root / 'tools/ota.py')
ota = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ota)
defaults = json.loads((root / 'docs/analysis-defaults.json').read_text())['parameters']

class Migration(unittest.TestCase):
    def test_preserve_old_parameters_and_append_defaults(self):
        for count in (30, 32, len(defaults)):
            old = dict(schema=1, model='thermal-v1', revision=17, saved=True,
                       parameters=dict(list(defaults.items())[:count]))
            old['parameters']['ambient_c'] = 27.5
            after = copy.deepcopy(old)
            after['parameters'] = {**defaults, **old['parameters']}
            ota.verify_model(old, after)
            for key in ('ambient_c', 'thermal_hold_s', 'refuel_urgent_c'):
                changed = copy.deepcopy(after)
                changed['parameters'][key] += 1
                with self.assertRaises(AssertionError):
                    ota.verify_model(old, changed)
            for key in ('schema', 'revision'):
                changed = copy.deepcopy(after)
                changed[key] += 1
                with self.assertRaises(AssertionError):
                    ota.verify_model(old, changed)
            after['saved'] = False
            with self.assertRaises(AssertionError):
                ota.verify_model(old, after)

    def test_unknown_shape_is_rejected(self):
        old = dict(schema=1, model='thermal-v1', revision=1, saved=True, parameters={})
        new = {**old, 'parameters': defaults}
        with self.assertRaises(AssertionError):
            ota.verify_model(old, new)

if __name__ == '__main__':
    unittest.main()
