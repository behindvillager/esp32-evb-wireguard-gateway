#!/bin/bash

# Generate WireGuard private and public keys
wg genkey | tee privatekey | wg pubkey > publickey

# Output the generated keys
echo "Private Key: $(cat privatekey)"
echo "Public Key: $(cat publickey)"

# Clean up the key files
rm privatekey publickey