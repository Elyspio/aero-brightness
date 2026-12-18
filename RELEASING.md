# Publishing a release

The Git repository contains the build inputs. Keep the binary packages in
GitHub Releases so that people can download them without cloning the project.

## First push

Create an empty repository named `elyspio/aero-brightness` on GitHub.
Do not initialize it with a README or license. In the local repository,
check that `origin` points to your repository before pushing.

```sh
git remote -v
git push -u origin main
git push origin v1.0.0
```

## Release files

1. Check out the tag you intend to publish. Run `make clean && make rpm`
   on the target Fedora release. This replaces the local build outputs.
2. Run `(cd dist && sha256sum -c SHA256SUMS && rpm -K --nosignature ./*.rpm)`.
   The checks detect corruption. They do not authenticate the publisher.
3. Test the binary RPM on a matching laptop, including both brightness
   keys and a keyboard reconnect. Check that only one virtual input device
   is present.
4. In GitHub Releases, create a draft from the same tag and attach all
   four files in `dist/`. Identify the Fedora version, architecture, tested
   USB ID and signing status in the release notes. Publish when ready.

Alternatively, use the complete artifact from the GitHub Actions run for the
tag. The workflow builds on the latest stable Fedora image, so check the
Fedora version in the RPM filename. Keep each checksum file with the exact
binaries it was built with. The workflow itself has read-only permissions
and does not publish a release.

For the next version, update `Version`, reset `Release` to 1 and add a
changelog entry in `aero-brightness.spec`. Update the examples in the README,
commit the changes, then create a matching Git tag.
