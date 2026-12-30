[![Português](https://img.shields.io/badge/lang-pt--BR-green)](docs/pt-BR/SECURITY.md)

# Security policy

## Report a vulnerability privately

Use the [private report form](https://github.com/euMts/ai-usage-visualizer/security/advisories/new) on GitHub. Do not open a public issue.

Include the affected commit or version, the impact, and the minimum steps to reproduce it. Remove credentials and personal data. Please allow time for a fix before publishing details.

Only the latest release and the latest commit on `main` receive security fixes.

## Known limits

- The web form uses HTTP with Basic authentication. Anyone able to read traffic on your network can see the login and the API key. Use a trusted network and never expose the board to the internet.
- The Wi-Fi password, API URL, and API key are stored unencrypted in the board's flash. Someone with physical access can read them.
- The board accepts plain HTTP API URLs. Prefer HTTPS, especially outside your local network.
- The usage API listens on every network interface over plain HTTP and requires its key. The key is stored in `~/.local/share/ai-usage-visualizer`, readable only by your user. To replace it, run `make api-remove` and `make api`.
- The browser page of the usage API needs no key, but it answers only to the computer that runs it. Other users of that computer can see the usage percentages.
- The hotspot uses WPA2 with the password on the display, so anyone who can see the display can join it and open the web form.
- Updates come from this repository's GitHub Releases over HTTPS. The board checks the server certificate and the integrity of the file, but the firmware is not signed: whoever can publish a release here can change what boards install.
- `.env` and `wifi.txt` hold the Wi-Fi password in plain text. Keep `.env` on your computer only. Delete `wifi.txt` from the card after setup.

## Protect your credentials

Give the board an API key that can only read usage percentages. Do not enter your Claude or OpenAI account tokens in the form. Revoke the key if the board is lost, and run `python3 -m platformio run -t erase` with `PYTHONPATH=.tools` before giving the board away. This erases the firmware and all saved settings.
