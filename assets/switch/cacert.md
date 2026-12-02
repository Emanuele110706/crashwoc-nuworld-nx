# cacert.pem

The certificate authorities the Switch port's updater trusts when it talks to GitHub (`src/platform/switch/net_nx.c`
hands this file to libcurl; mbedTLS has no certificates of its own on the console). It is compiled into `NuWorld.nro`.

- What it is: Mozilla's CA bundle, as the Python package `certifi` 2026.10.18 ships it (117 certificates, SHA-256
  `d87887200c9a705dccc937b9b83b5e67e47024c4a4b7f9dd15700c72e0f55453`).
- To renew it: `pip install --upgrade certifi`, copy `python3 -c "import certifi; print(certifi.where())"` over
  `cacert.pem`, and update the line above. Do it every few releases: a new `NuWorld.nro` is what brings the
  console a newer list, and a console that cannot reach GitHub with the old list has to be updated by hand once.
- The updater also needs the console's clock to be right: a certificate that "has not started yet" or "has expired"
  is refused, so a wrong date shows up as a certificate error.
