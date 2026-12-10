# Unreleased developer preview

This review restores advertising through `startProvisioning()`, adds a small plaintext bench example and a secure-mode refusal example, and exercises retry and reset state with host doubles. Use an isolated test network and disposable credentials.

Authenticated provisioning remains gated on peer trust establishment, authenticated transfer, replay prevention and independent physical verification. The experimental cryptography API is evolving. The ECDH public-key encoding now follows the mbedTLS TLS ECPoint format. Consumers of those helpers would need to update both ends together.

See the [bench instructions](tests/hardware/README.md) for the physical verification procedure.
