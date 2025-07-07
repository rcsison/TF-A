Advisory TFV-12 (CVE-2024-5660)
================================

+----------------+-----------------------------------------------------------------+
| Title          | When Hardware Page Aggregation (HPA) is enabled memory          |
|                | accesses may be translated incorrectly.                         |
+================+=================================================================+
| CVE ID         | `CVE-2024-5660`_                                                |
+----------------+-----------------------------------------------------------------+
| Date           | Reported on 05 June 2024                                        |
+----------------+-----------------------------------------------------------------+
| Versions       | TF-A version from v2.2 to v2.12                                 |
| Affected       | LTS releases lts-v2.8.0 to lts-v2.8.26                          |
|                | LTS releases lts-v2.10.0 to lts-v2.10.10                        |
+----------------+-----------------------------------------------------------------+
| Configurations | Arm CPUs with Hardware Page Aggregation (HPA) running in        |
| Affected       | environments where a modified, untrusted guest OS may           |
|                | operate, especially with specific hypervisors.                  |
+----------------+-----------------------------------------------------------------+
| Impact         | Potential for a compromised guest OS to attack the host via     |
|                | HPA mechanism, resulting in possible information disclosure.    |
+----------------+-----------------------------------------------------------------+
| Fix Version    | https://review.trustedfirmware.org/q/topic:%22sm/fix_erratum%22 |
|                | Also see mitigation guidance in the `Official Arm Advisory`_    |
+----------------+-----------------------------------------------------------------+
| Credit         | Arm                                                             |
+----------------+-----------------------------------------------------------------+

Description
-----------

A vulnerability has been identified in certain Arm CPUs implementing the
Hardware Page Aggregation (HPA) feature. In environments utilizing virtualization,
a specially crafted or compromised guest operating system could exploit this
vulnerability to affect the host system. This could potentially lead to information
disclosure depending on the deployment scenario and
hypervisor configuration.

Mitigation and Recommendations
------------------------------

Arm recommends following the mitigation steps and configuration changes described in the
official advisory. Users should refer to the latest firmware updates as provided by vendors
and ensure that HPA-related security mitigations are enabled where applicable.

For further technical information, affected CPUs, and detailed guidance, refer to the
full `Official Arm Advisory`_.

.. _CVE-2024-5660: https://cve.mitre.org/cgi-bin/cvename.cgi?name=CVE-2024-5660
.. _Official Arm Advisory: https://developer.arm.com/documentation/110324/latest
