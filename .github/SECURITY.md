# Security

This policy covers the ROS 2 and native builds of the `sick_scan_xd` driver
for SICK LiDAR and radar sensors.

## Supported Versions

Security fixes are developed on the default branch and included in a later
release. Use the latest release and check the [changelog](../CHANGELOG.rst)
before updating.

## Reporting a Vulnerability

> [!IMPORTANT]
> Keep vulnerability details out of public GitHub issues and pull requests.

Report issues in the driver, other SICK software or devices to the
[SICK Product Security Incident Response Team](https://www.sick.com/psirt)
at [psirt@sick.de](mailto:psirt@sick.de) in English or German.
See [SICK's security.txt](https://www.sick.com/.well-known/security.txt) for encryption details.

Include the commit, build mode, sensor model if relevant, observed impact
and safe reproduction steps. Remove credentials and personal data from logs
and recordings before sharing them.

## Usage Limitations and Security Guidelines

### Safety and Access Control

Do not rely on driver output for safety functions, access control or
authorization. Follow the sensor's operating instructions and maintain
independent safety measures. Assess the effects of missing or stale data
on downstream applications.

### Data Protection

Point clouds, radar measurements and recordings may reveal information
about people or their surroundings. Limit collection, access and retention
to what the application requires and follow applicable privacy rules.

### Operating Environment and Access Rights

- Restrict physical and network access to sensors, hosts and network equipment.
  Allow only the TCP and UDP traffic required by the deployment.
- Run the driver with least privilege. Restrict changes to launch files,
  parameters and sensor settings to authorized users.
- For ROS 2, restrict access to topics and services, especially those that
  send sensor commands. Secure the sensor connection separately from DDS.
- For native builds, restrict access to the application that loads the
  driver and processes sensor data.

## Dependency Review

The `Source inventory` check creates an inventory of the bundled sources and
dependencies. It does not search for vulnerabilities, because this requires
internet access. To compare the inventory with published advisories, run the
following commands from the repository root with Python 3.10+ and
[Grype](https://github.com/anchore/grype), for example before a release.

```sh
python3 tools/source_sbom.py > sick_scan_xd.cdx.json
grype sbom:sick_scan_xd.cdx.json -o json > grype.json
python3 tools/check_sbom.py grype.json
```

The inventory covers bundled sources, ROS manifests, CMake packages, Python
imports and selected Docker test dependencies. Review the bundled list and
import mappings when adding libraries. Unversioned entries need a separate
check against installed versions. Scan the deployed system or image for
transitive packages and runtime libraries.

Grype matches require review. The check recognizes two Debian TinyXML
backports by CVE, component, version and parser checksum. Recheck the
[Debian fixes](https://security-tracker.debian.org/tracker/source-package/tinyxml)
before updating the checksum. The raw report retains both matches.
