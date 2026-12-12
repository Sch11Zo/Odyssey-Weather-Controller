# Architecture

The ASI is loaded into the game by an external ASI loader. It checks the supported game build and instruction signatures before applying weather overrides. The desktop panel uses Qt widgets and communicates with the engine through local command and status files. Preferences are stored separately in JSON. The engine provides manual and automatic weather modes, foreground handling and a stop control. Runtime executable-memory allocation and instruction patching are security-sensitive operations. The archived engine build disables stack protection; this is a known hardening limitation, not a recommendation. No claim is made that these operations explain all antivirus detections.

The panel exposes links to the author and reference mod through its credits dialog. The intended weather control workflow does not require networking. Third-party runtime behavior has not been independently audited.
