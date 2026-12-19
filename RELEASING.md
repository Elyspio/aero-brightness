# Publishing a release

1. Update the spec version, release, changelog and README. Commit the changes.
2. Run `make check` and `make rpm` on Fedora 45. Test an upgrade from the
   previous release, a stopped service, hardware keys, a device change,
   reconnect and removal. Check for a single virtual input device.
3. Push the commit to GitHub and check the Fedora RPM workflow. Tag the
   same commit (for example, `git tag -s v1.0.1 -m 'Release v1.0.1'` with
   a configured signing key). Push the tag after the checks pass.
4. Run `make release` from a clean checkout of the tag. This verifies
   the version and commit and rebuilds the files under `dist/`. Run
   `(cd dist && sha256sum -c SHA256SUMS && rpm -K --nosignature ./*.rpm)`.
   Checksums detect corruption. They do not authenticate the publisher.
5. Draft the GitHub release for that tag. Attach the RPM, source RPM,
   source archive and SHA256SUMS from the same build. Include the Fedora
   version, architecture, tested USB ID and signing status. Verify the
   uploaded digests, publish, then download and compare the public assets.

The workflow builds as an unprivileged user in a Fedora 45 container. It
has read-only repository permissions and uploads a CI artifact. Publishing
is a separate step. Keep release packages out of Git.
