# DNS Resolver

This python script implements a DNS resolver that can perform both **iterative** and **recursive** DNS lookups. The iterative resolver starts from root DNS servers and follows the delegation chain, while the recursive resolver relies on a system-configured DNS resolver.

## Features
- **Iterative DNS Resolution:** Queries root servers, TLD servers, and authoritative servers step by step.
- **Recursive DNS Resolution:** Uses the system's default DNS resolver for a single-step resolution.
- **Handles Failures:** Detects and reports errors in DNS resolution.
- **Timeout Handling:** Ensures queries do not hang indefinitely.

## Installation
Ensure you have Python 3 installed. You also need the `dnspython` package, which can be installed using:

```
pip install dnspython
```

## Usage
Run the script with either `iterative` or `recursive` mode:
```
python3 dnsresolver.py <mode> <domain>
```

### Example:
#### Iterative Lookup:
```
python3 dnsresolver.py iterative google.com
```
#### Recursive Lookup:
```
python3 dnsresolver.py recursive google.com
```

## Code Overview
- `send_dns_query(server, domain)`: Sends a DNS query to the specified server.
- `extract_next_nameservers(response)`: Extracts NS records and resolves them to IPs.
- `iterative_dns_lookup(domain)`: Implements iterative DNS resolution starting from root servers.
- `recursive_dns_lookup(domain)`: Uses the system's DNS resolver for recursive lookup.
- `__main__ block`: Handles command-line arguments and executes the chosen resolution mode.

## Changes made and Explanation
**1. Implemented `send_dns_query()` to Perform UDP Queries**
```
response = dns.query.udp(query, server, timeout=TIMEOUT)
return response
```
- Implemented it by using dns.query.udp() to send a DNS query over UDP and receive the response.
- This is essential for querying nameservers and retrieving DNS records.

**2. Implemented extract_next_nameservers() to Resolve NS Records**
```
for ns_name in ns_names:
    try:
        answer = dns.resolver.resolve(ns_name, "A")  # Resolve NS hostname to IP
        for rdata in answer:
            ns_ip = rdata.to_text()  # Store resolved IP
            ns_ips.append(ns_ip)  
            print(f"Resolved {ns_name} to {ns_ip}")  # Print resolved NS IP
    except Exception as e:
        print(f"[WARNING] Could not resolve NS {ns_name}: {e}")
```
- Added logic to:
  - Extract NS names from the response.
  - Use dns.resolver.resolve() to resolve each NS hostname to its corresponding IP.
  - Store and return the resolved IP addresses.
- This step is necessary because iterative DNS resolution requires querying the next authoritative nameservers.

**3. Iterative Querying for Nameservers Instead of Just One**

Given code had
```
ns_ip = next_ns_list[0]
```
Changed it to
```
for ns_ip in next_ns_list:
```
- Given code only used the first nameserver in next_ns_list, but changed code iterates over all nameservers.
- This ensures that if one nameserver fails, the next one is tried, improving reliability.

**4. Fixed `recursive_dns_lookup()` Implementation**
```
try:
        # Fetch NS records first
        ns_records = dns.resolver.resolve(domain, "NS")
        for rdata in ns_records:
            print(f"[SUCCESS] {domain} -> {rdata}")  # Print NS records

        answer = dns.resolver.resolve(domain, "A")
        for rdata in answer:
            print(f"[SUCCESS] {domain} -> {rdata}")
```
- In the original code, the variable answer was referenced before being assigned.
- The fix ensures `dns.resolver.resolve(domain, "A")` is called first, so answer is properly assigned before iterating over it.
- Nameserver (NS) records indicate which authoritative servers can provide an answer for the domain. Fetching and printing them helps understand how the domain is resolved.
- This step aligns with how recursive resolution relies on authoritative nameservers before fetching the final A record.


**5. Implemented Proper Stage Progression (`ROOT → TLD → AUTH`)**
```
if stage == "ROOT":
    stage = "TLD"
elif stage == "TLD":
    stage = "AUTH"
```
- The DNS resolution process follows a hierarchical order:
`Root Servers → TLD Servers → Authoritative Servers`
- Added logic to track which stage the query is at and update it accordingly.

## Example Output
#### Iterative Lookup:
```
python3 dnsresolver.py iterative google.com
[Iterative DNS Lookup] Resolving google.com
[DEBUG] Querying ROOT server (198.41.0.4) - SUCCESS
Extracted NS hostname: l.gtld-servers.net.
Extracted NS hostname: j.gtld-servers.net.
Extracted NS hostname: h.gtld-servers.net.
Extracted NS hostname: d.gtld-servers.net.
Extracted NS hostname: b.gtld-servers.net.
Extracted NS hostname: f.gtld-servers.net.
Extracted NS hostname: k.gtld-servers.net.
Extracted NS hostname: m.gtld-servers.net.
Extracted NS hostname: i.gtld-servers.net.
Extracted NS hostname: g.gtld-servers.net.
Extracted NS hostname: a.gtld-servers.net.
Extracted NS hostname: c.gtld-servers.net.
Extracted NS hostname: e.gtld-servers.net.
Resolved l.gtld-servers.net. -> 192.41.162.30
Resolved j.gtld-servers.net. -> 192.48.79.30
Resolved h.gtld-servers.net. -> 192.54.112.30
Resolved d.gtld-servers.net. -> 192.31.80.30
Resolved b.gtld-servers.net. -> 192.33.14.30
Resolved f.gtld-servers.net. -> 192.35.51.30
Resolved k.gtld-servers.net. -> 192.52.178.30
Resolved m.gtld-servers.net. -> 192.55.83.30
Resolved i.gtld-servers.net. -> 192.43.172.30
Resolved g.gtld-servers.net. -> 192.42.93.30
Resolved a.gtld-servers.net. -> 192.5.6.30
Resolved c.gtld-servers.net. -> 192.26.92.30
Resolved e.gtld-servers.net. -> 192.12.94.30
[DEBUG] Querying TLD server (192.41.162.30) - SUCCESS
Extracted NS hostname: ns2.google.com.
Extracted NS hostname: ns1.google.com.
Extracted NS hostname: ns3.google.com.
Extracted NS hostname: ns4.google.com.
Resolved ns2.google.com. -> 216.239.34.10
Resolved ns1.google.com. -> 216.239.32.10
Resolved ns3.google.com. -> 216.239.36.10
Resolved ns4.google.com. -> 216.239.38.10
[DEBUG] Querying AUTH server (216.239.34.10) - SUCCESS
[SUCCESS] google.com -> 142.250.192.238
Time taken: 0.516 seconds
```

#### Recursive Lookup:
```
python3 dnsresolver.py recursive google.com
[Recursive DNS Lookup] Resolving google.com
[SUCCESS] google.com -> ns4.google.com.
[SUCCESS] google.com -> ns3.google.com.
[SUCCESS] google.com -> ns1.google.com.
[SUCCESS] google.com -> ns2.google.com.
[SUCCESS] google.com -> 172.217.167.206
Time taken: 0.016 seconds
```

## Observations
- The iterative resolver follows a real DNS resolution path, making it slower but more transparent.
- The recursive resolver is faster but depends on an external DNS service.

## Note
Root server IPs are hardcoded for the iterative lookup.

## Collaborators
- Nimmala Rithika Redddy - 220716
- Sanapala Jaswanth - 220955