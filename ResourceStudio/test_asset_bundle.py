"""Focused checks for manifest integrity and non-overwriting asset materialization."""
from pathlib import Path
from tempfile import TemporaryDirectory

import asset_bundle


def test_create_verify_materialize() -> None:
    with TemporaryDirectory() as temporary:
        root = Path(temporary)
        client = root / 'source-client'
        server = root / 'source-server'
        (client / 'Item').mkdir(parents=True)
        (server / 'Item').mkdir(parents=True)
        (client / 'Item' / 'pet.dds').write_bytes(b'DDS small test')
        (server / 'Item' / 'pet.dds').write_bytes(b'DDS small test')
        (client / 'AccountServer.ini').write_text('secret text is excluded', encoding='utf-8')
        manifest_file = root / 'manifest.json'
        manifest = asset_bundle.create(client, server, manifest_file, 'fixture-release')
        assert manifest['file_count'] == 2
        assert asset_bundle.verify(asset_bundle.load(manifest_file), client, server) == []
        destination = root / 'materialized'
        asset_bundle.materialize(manifest, client, server, destination)
        assert (destination / 'Client' / 'Item' / 'pet.dds').read_bytes() == b'DDS small test'
        assert not (destination / 'Client' / 'AccountServer.ini').exists()
        try:
            asset_bundle.materialize(manifest, client, server, destination)
        except FileExistsError:
            pass
        else:
            raise AssertionError('Existing destination must be refused')
        (client / 'Item' / 'pet.dds').write_bytes(b'tampered')
        assert asset_bundle.verify(manifest, client, server)


def test_reject_traversal() -> None:
    try:
        asset_bundle.safe_relative('../outside.dds')
    except ValueError:
        pass
    else:
        raise AssertionError('Parent traversal must be refused')


if __name__ == '__main__':
    test_create_verify_materialize()
    test_reject_traversal()
    print('asset bundle tests passed')
