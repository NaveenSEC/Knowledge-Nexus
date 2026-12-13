# Diagnostic Sessions: UDS 0x27 and 0x29

Securing diagnostic access to ECUs with UDS (ISO 14229): Security Access (0x27) and Authentication (0x29).

**Diagrams in this folder:** ISO 14229 family · UDS client-server · 0x27 variants · why 0x29 replaced 0x27 · 0x29 variants · APCE uni/bi with session keys · ACR uni/bi symmetric and asymmetric · ACR ECDSA P-256 sequence. Editable sources are in [diagram-sources](diagram-sources/).

#### Diagnostic sessions (0x10) and security
- **Default session (0x01):** active after reset; only harmless services, no security needed
- **Programming session (0x02):** used for flashing; needs security (0x27 or 0x29) before download (0x34)
- **Extended session (0x03):** for coding, calibration and routines; protected services need security
- Unlocked security state is lost when the session changes back to default or the ECU resets

### Diagnostics with the UDS Service 29 “Authentication”
#### ISO14229 
- **ISO14229**: Unified Diagnostic Services (UDS), specifying the application layer requirements for automotive electronic control unit (ECU) diagnostics
- **Client-Server Model:** Operates with an external diagnostic tester as the client and the vehicle ECU as the server
- **OSI Layer Position:** Covers the Application Layer (Layer 7) and works alongside Session Layer (Layer 5) specifications
- **Consolidation:** Merges older legacy diagnostic protocols like KWP2000 (ISO 14230) and Diagnostics on CAN (ISO 15765) into a single manufacturer-independent standard

#### Core Functions & Services
- **Diagnostic Sessions:** Manages operational states (e.g., Default, Programming, and Extended Diagnostic Sessions)
- **Security Access:** Protects sensitive functions (like firmware flashing or calibration) via a seed-and-key authentication challenge
- **Fault Memory (DTCs):** Reads and clears Diagnostic Trouble Codes using services like 0x19 and 0x14
- **Data Read/Write:** Requests real-time sensor values, identification data, and parameter updates via Data Identifiers (DIDs)
- **Routine Control & Flashing:** Starts or stops onboard routines, controls I/O actuators, and handles memory uploads/downloads for firmware updates

#### Key Parts of the ISO 14229 Family
- **ISO 14229-1:** Application layer requirements (updated to Edition 4 in June 2026).
- **ISO 14229-2:** Session layer services and configuration.
- **ISO 14229-3 to -8:** Specialized implementation requirements for CAN (DoCAN), FlexRay, LIN, and Internet Protocol (DoIP)

![ISO 14229 family](ISO14229_Family.png)

![UDS client-server diagnostics](UDS_Client_Server.png)

### Motivation for 0x29
- Formely, diagnostics security was depended on Service 27 “Security Access”
- **Service 27 is breachable and it weakans the ECU**, and the vehicle eventually. But it came to an end, with Service 29 “Authentication”

### Why this replaced Service 0x27
- Service 0x27 - Seed-and-key scheme, usually with one secret algorithm or key shared across a whole ECU family
- Once someone reverse-engineers it from one ECU or one leaked tool, every vehicle with that ECU is open
- It has no notion of who the
  - tester is,
  - no roles,
  - no expiry,
  - no revocation and
  - no session keys
- Service 0x29 fixes each of these
- APCE in particular gives individual identities, scoped rights and revocable trust, and either approach can bootstrap session keys for protecting the traffic that follows

### UDS_0x27_Variants_Comparison
![UDS 0x27 Security Access variants compared](UDS_0x27_Variants_Comparison.png)

### Choices: APCE Vs ACR
  - APCE suits large tool fleets, aftermarket or independent workshop access, and anywhere you need roles or revocation
  - ACR suits closed environments such as end-of-line production, a single OEM tool, or ECUs too constrained for certificate parsing. Use the asymmetric flavour unless the symmetric keys are diversified per ECU.

### What is the Authentication Service?
- Service 29 in the Unified Diagnostic Services (UDS) protocol, known as “Authentication,” was added in a 2020 update to the standard
- Provides a more modern approach to authentication compared to the Security Access (0x27) service
- Service includes **bidirectional authentication with PKI-based Certificate Exchange**, offering a standardized method for secure communication and access control within automotive electronic systems
- Crucial during
  - Downloading
  - Uploading routines and data
  - Reading from specific memory in a server, where improper handling could harm vehicle components or compromise compliance standards
  - Prevent data security breaches when retrieving data from a server
  - **Service offers two security approaches**
  
 #### Two Security approaches
 - PKI Certificate Exchange
   - Based on **PKI certificate exchange using asymmetric cryptography**, employing
     - **Card Verifiable Certificate (CVC) (ISO 7816–8)** - **Relation to ISO/IEC 7816-8**
       -  Lightweight digital certificate designed specifically to be parsed and verified by resource-constrained devices, such as smart cards and ePassports, which have limited memory and processing power.
       -  Unlike heavy X.509 certificates that use complex ASN.1 parsing and dynamic trees, CVCs use a **straightforward Type–Length–Value (TLV) structure with fixed-length or max-length fields in a strictly defined order**.
       -  Compact Size: Much smaller footprint than standard X.509 certificates
       -  Fast Parsing: Fixed TLV fields allow chips to validate certificates without holding large nested structures in RAM.
     - **X.509 (ISO/IEC 9594–8, RFC 5280, RFC 5755, IEEE 1609.2) formats**.
 - Challenge-response procedure without PKI certificates
   - Utilizes a **challenge-response procedure without PKI certificates**, either through **asymmetric cryptography with software authentication tokens** or **symmetric cryptography**.

#### High-Level Concept - Service 29 security concepts
![UDS 0x29 variants compared](UDS_0x29_Variants_Comparison.png)

#### Low-Level Concept - Service 29 security concepts - Big picture: why Service 0x29 replaced 0x27
![Why Service 0x29 replaced 0x27](Why_0x29_Replaced_0x27.png)

### PKI Certificate Exchange
#### Authentication with PKI Certificate Exchange (APCE)
- PKI Challenge-response procedure without PKI certificates
- Several functions for authentication and certificate management
- Ending an authenticated state?
- Unidirectional and bidirectional authentication
- Proof of ownership (POWN) transmission
- Independent certificate transfer
- **Key prerequisites:** Client and server having respective certificates and private keys.
- **Key Response = Proof of Ownership**

![APCE bidirectional with session keys](APCE_BI_Session_Keys.png)

![uds_0x29_acr_ecdsa_p256_sequence](uds_0x29_acr_ecdsa_p256_sequence.png)

The authentication process, depending on unidirectional or bidirectional needs, involves a series of steps including challenge creation, certificate verification, ephemeral key pair generation for session key establishment, and proof of ownership calculation

#### Authentication with Challenge-Response (ACR)
- Asymmetric cryptography with software authentication tokens

##### Bidirectional ACR exchange

![ACR bidirectional asymmetric](ACR_BI_Asymmetric.png)

####### Symmetric cryptography

### Authentication with PKI Certificate Exchange (APCE) - Unidirectional Mode + Session Keys
![APCE_UNI_Session_keys](APCE_UNI_Session_keys.png)

### Authentication with PKI Certificate Exchange (APCE) - Bidirectional Mode + Session Keys
![APCE_BI_Session_Keys](APCE_BI_Session_Keys.png)

### Authentication with Challenge-Response (ACR) - Bidirectional Mode + Aymmetric
![ACR_BI_Asymmetric](ACR_BI_Asymmetric.png)

### Authentication with Challenge-Response (ACR) - Unidirectional Mode + Symmetric
![ACR_Uni_Symmetric](ACR_UNI_Symmetric.png)

### Authentication with Challenge-Response (ACR) - Unidirectional Mode + Aymmetric
![ACR_BI_Symmetric](ACR_BI_Symmetric.png)

### UDS_0x29_Variants_Comparison
![UDS_0x29_Variants_Comparison](UDS_0x29_Variants_Comparison.png)

### What I learned
- UDS Service - 0x27 is Weak and Vulnerable
- UDS Service - 0x29 Authentication Service is more robust
- Types
  - Authentication with PKI Certificate Exchange (APCE) - Unidirectional or Bi-directional mode
    - Asymmetric
    - Types of Certificates
      - CVC ISO 7816-8
      - X.509 (ISO/IEC 9594–8, RFC 5280, RFC 5755, IEEE 1609.2)
  - Authentication with Challenge-Response (ACR) - Unidirectional or Bi-directional mode
    - Asymmetric
    - Symmetric
- Key Response = Proof of Ownership

### Reference
https://medium.com/@mkklyci/implementing-advanced-secure-diagnostics-with-uds-authentication-service-29h-9b1b9ec762ec

   

 

  

  
