# Security

This policy covers the ROS 2 and native builds of this `sick_scan_xd` fork
for SICK LiDAR and radar sensors.

## Reporting a Vulnerability

> [!IMPORTANT]
> Keep vulnerability details out of public GitHub issues and pull requests.

For issues affecting upstream SICK software or devices, contact the
[SICK Product Security Incident Response Team](https://www.sick.com/psirt)
at [psirt@sick.de](mailto:psirt@sick.de) in English or German.
See [SICK's security.txt](https://www.sick.com/.well-known/security.txt) for encryption details.

For issues specific to this fork, use GitHub's **Report a vulnerability**
option if available. Otherwise, ask the fork maintainer for a private channel
without disclosing details.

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
