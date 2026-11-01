"""Protect decision identity and distinguish missing artwork from unresolved mapping."""
import importlib.util
import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

spec = importlib.util.spec_from_file_location('registry', Path(__file__).resolve().parents[1] / 'scripts/skillImageRegistry.py')
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class RegistryTests(unittest.TestCase):
    def test_renaming_and_duplicate_downloads_preserve_image_identity(self):
        with tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parents[1]/'tmp') as tmp:
            self.assertTrue(Path(tmp).resolve().is_relative_to(Path(__file__).resolve().parents[1]/'tmp'))
            root = Path(tmp)
            images = root / 'SkillImages'
            images.mkdir()
            downloads = root / 'downloads'
            downloads.mkdir()
            original = images / 'selected.png'
            original.write_bytes(b'unchanged image contents')
            (downloads / 'renamed.png').write_bytes(original.read_bytes())
            key = module.digest(original)
            value = dict(sourceRoots=[str(images), str(downloads)], images={key:dict(path='SkillImages/selected.png',locations=[])})
            with patch.multiple(module, ROOT=root, IMAGES=images, REGISTRY=images/'registry.json'):
                module.sync_sources(value)
                self.assertEqual(len(value['images']), 1)
                self.assertEqual(len(value['images'][key]['locations']), 2)
                (downloads/'linked').mkdir()
                (downloads/'renamed.png').rename(downloads/'linked/other-name.png')
                module.sync_sources(value)
                self.assertEqual(len(value['images']), 1)
                self.assertEqual(value['images'][key]['path'], 'SkillImages/selected.png')
                self.assertTrue(any('linked/other-name.png' in p for p in value['images'][key]['locations']))

    def test_unresolved_does_not_become_missing_and_pending_does_not_become_installed(self):
        with tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parents[1]/'tmp') as tmp:
            self.assertTrue(Path(tmp).resolve().is_relative_to(Path(__file__).resolve().parents[1]/'tmp'))
            root=Path(tmp); images=root/'SkillImages'; (images/'Listen').mkdir(parents=True)
            skills=[dict(nr=n,skillName_de=f'Skill {n}',type='passive',charClass=['Example']) for n in range(1,5)]
            index=[dict(nr=1,availabilityReview='unresolved',installationStatus='no-current-selection',draftImages=[],uncertainCandidateNumbers=[]),
                   dict(nr=2,availabilityReview='existing-confirmed-by-user',installationStatus='no-current-selection',draftImages=[],uncertainCandidateNumbers=[]),
                   dict(nr=3,availabilityReview='selected',installationStatus='pending',draftImages=[],uncertainCandidateNumbers=[]),
                   dict(nr=4,availabilityReview='unresolved',installationStatus='no-current-selection',draftImages=[],uncertainCandidateNumbers=[])]
            module.write(images/'skill-image-index.json',dict(skills=index))
            value=dict(skills={str(n):dict(selectedImageId='abc' if n==3 else None,legacyImages=[],explicitlyMissing=n==4) for n in range(1,5)},
                       images={'abc':dict(path='SkillImages/source.png')},reviewedInventory=dict(images=[]))
            with patch.multiple(module,ROOT=root,IMAGES=images):
                module.report(value,skills)
            statuses={s['number']:s['status'] for s in json.loads((images/'status.json').read_text())['skills']}
            self.assertEqual(statuses,{1:'unresolved',2:'known',3:'pending',4:'missing'})

    def test_migration_cannot_overwrite_established_decisions(self):
        with tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parents[1]/'tmp') as tmp:
            self.assertTrue(Path(tmp).resolve().is_relative_to(Path(__file__).resolve().parents[1]/'tmp'))
            path=Path(tmp)/'registry.json'; path.write_text('{"established":true}')
            with patch.object(module,'REGISTRY',path):
                with self.assertRaises(AssertionError): module.migrate()
            self.assertEqual(path.read_text(),'{"established":true}')


if __name__=='__main__':
    unittest.main()
