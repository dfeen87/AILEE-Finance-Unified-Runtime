# AILLE Framework - REST API Documentation

## Overview

The AILLE Framework REST API provides HTTP endpoints for making validated algorithmic decisions over the network. This enables integration with:
- Web applications
- Microservices architectures
- Remote trading systems
- Multi-language environments (Python, JavaScript, Java, etc.)

## Quick Start

### 1. Setup

Download the required dependency:
```bash
./setup_rest_api.sh
```

The script fetches the pinned cpp-httplib source and verifies its SHA-256 before
replacing the bundled header. Do not substitute an unverified header version.

### 2. Build

```bash
make rest_api_server
```

### 3. Run

```bash
./rest_api_server [port] [host]
```

Default configuration:
- **Port:** 8080
- **Host:** 127.0.0.1 (loopback only)

Examples:
```bash
# Run on default port 8080, accessible only from this machine
./rest_api_server

# Run on custom port
./rest_api_server 9000

# Select a local interface explicitly
./rest_api_server 8080 127.0.0.1
```

## API Endpoints

### GET /

**Description:** Welcome page with API documentation

**Response:** HTML page with usage examples

**Example:**
```bash
curl http://localhost:8080/
```

---

### GET /health

**Description:** Health check endpoint

**Response:**
```json
{
  "status": "healthy",
  "service": "AILLE Framework REST API",
  "timestamp": 1234567890123456789
}
```

**Example:**
```bash
curl http://localhost:8080/health
```

---

### GET /api/info

**Description:** Get API information and available endpoints

**Response:**
```json
{
  "name": "AILLE Framework REST API",
  "version": "1.0.0",
  "description": "AI-Load Integrity and Layered Evaluation Framework",
  "endpoints": {
    "GET /health": "Health check",
    "GET /api/info": "API information",
    "POST /api/decision": "Make a decision based on model signals"
  }
}
```

**Example:**
```bash
curl http://localhost:8080/api/info
```

---

### POST /api/decision

**Description:** Make a validated AILLE decision based on model signals

**Request Body:** JSON array of model signals

```json
[
  {
    "value": 0.05,
    "confidence": 0.85,
    "model_id": 0
  },
  {
    "value": 0.03,
    "confidence": 0.72,
    "model_id": 1
  }
]
```

**Request Fields:**
- `value` (float, required): Model prediction value
- `confidence` (float, required): Confidence score (0.0-1.0)
- `model_id` (int, optional): Model identifier (default: 0)

The REST request does not accept governance authorization from the caller.
This endpoint returns an advisory decision with `execution_authorized: false`;
it does not authorize or submit orders.

**Response:**
```json
{
  "status": "valid",
  "final_value": 0.0415,
  "confidence": 0.785,
  "models_agreed": 2,
  "fallback_used": false,
  "execution_authorized": false,
  "timestamp_ns": 1234567890123456789,
  "reasoning": "Consensus: 2 models",
  "contributing_models": [0, 1]
}
```

**Response Fields:**
- `status`: Decision status
  - `"valid"`: Decision passed all validation layers
  - `"rejected_low_confidence"`: Rejected due to low confidence
  - `"rejected_no_consensus"`: Models did not agree
  - `"fallback_activated"`: Using fallback mechanism
  - `"error_no_models"`: No models provided
- `final_value`: Validated decision value
- `confidence`: Overall confidence score
- `models_agreed`: Number of models that agreed
- `fallback_used`: Whether fallback was triggered
- `execution_authorized`: Explicit authorization bit; false for this advisory-only endpoint
- `timestamp_ns`: Nanosecond timestamp
- `reasoning`: Human-readable explanation
- `contributing_models`: IDs of models that contributed

**Example:**
```bash
curl -X POST http://localhost:8080/api/decision \
  -H "Content-Type: application/json" \
  -d '[
    {"value": 0.05, "confidence": 0.85, "model_id": 0},
    {"value": 0.03, "confidence": 0.72, "model_id": 1},
    {"value": 0.02, "confidence": 0.68, "model_id": 2}
  ]'
```

**Error Response (400 Bad Request):**
```json
{
  "error": "Invalid request format. Expected array of signals with value, confidence, and optional model_id"
}
```

**Error Response (500 Internal Server Error):**
```json
{
  "error": "Internal error: [error message]"
}
```

## Usage Examples

### Python

```python
import requests
import json

# API endpoint
url = "http://localhost:8080/api/decision"

# Model signals
signals = [
    {"value": 0.05, "confidence": 0.85, "model_id": 0},
    {"value": 0.03, "confidence": 0.72, "model_id": 1},
    {"value": 0.02, "confidence": 0.68, "model_id": 2}
]

# Make request
response = requests.post(url, json=signals)
decision = response.json()

# Process advisory/decision
if (decision["status"] == "valid"
        and decision["execution_authorized"] is True
        and decision["fallback_used"] is False):
    print("Eligible for separate provider authorization and risk checks")
    print(f"Confidence: {decision['confidence']}")
else:
    print(f"Advisory only or rejected: {decision['reasoning']}")
```

### JavaScript (Node.js)

```javascript
const axios = require('axios');

// API endpoint
const url = 'http://localhost:8080/api/decision';

// Model signals
const signals = [
    { value: 0.05, confidence: 0.85, model_id: 0 },
    { value: 0.03, confidence: 0.72, model_id: 1 },
    { value: 0.02, confidence: 0.68, model_id: 2 }
];

// Make request
axios.post(url, signals)
    .then(response => {
        const decision = response.data;
        if (decision.status === 'valid' && decision.execution_authorized === true &&
            decision.fallback_used === false) {
            console.log('Eligible for separate provider authorization and risk checks');
            console.log(`Confidence: ${decision.confidence}`);
        } else {
            console.log(`Advisory only or rejected: ${decision.reasoning}`);
        }
    })
    .catch(error => {
        console.error('Error:', error.message);
    });
```

### cURL

```bash
# Health check
curl http://localhost:8080/health

# Get API info
curl http://localhost:8080/api/info

# Make a decision
curl -X POST http://localhost:8080/api/decision \
  -H "Content-Type: application/json" \
  -d '[{"value": 0.05, "confidence": 0.85, "model_id": 0}]'

# Pretty print JSON response
curl -X POST http://localhost:8080/api/decision \
  -H "Content-Type: application/json" \
  -d '[{"value": 0.05, "confidence": 0.85, "model_id": 0}]' \
  | python -m json.tool
```

## Request Validation

`POST /api/decision` accepts one complete JSON array containing at most 64
signal objects. Each object requires numeric `value` and `confidence` members;
`model_id` is an optional signed integer and defaults to `0`. Unknown and
duplicate keys are rejected. Numeric tokens must follow JSON number syntax;
`value` must be finite and within `[-1e6, 1e6]`, and `confidence` must be finite
and within `[0, 1]`. Trailing data, truncated documents, and malformed evidence
return HTTP 400. Request bodies larger than 64 KiB return HTTP 413.

The endpoint evaluates advisory inputs without a governance authorization
context. Its `execution_authorized` response is false; neither a successful
HTTP status nor `DECISION_VALID` grants permission to execute.

## Network Access Configuration

The server binds to `127.0.0.1:8080` by default and is intended for local
development. To bind a different local address, pass it explicitly:

```bash
./rest_api_server 8080 127.0.0.1
```

Binding to `0.0.0.0` or another non-loopback address is an operator-controlled
network exposure. The server provides no authentication, authorization,
transport encryption, or rate limiting. Do not expose it directly to untrusted
networks or the public internet. Any remote deployment requires independently
configured authentication, TLS termination, network isolation and firewall
rules; this repository does not certify or secure such a deployment.

The maintained `examples/unified_server.cpp` also defaults to `127.0.0.1`; its
third command-line argument can explicitly select another bind address. Its
`POST /decision` endpoint accepts the same strict JSON signal array or the
legacy query form with exactly one `value` and `confidence` and an optional
`model_id`. It rejects missing, duplicate, malformed and mixed body/query
inputs. The standalone `WebSocketServer`, dashboard observer and FS gateway
bind to loopback; none provides authentication or transport encryption.

## Security Considerations

⚠️ **Important Security Notes:**

1. **No Built-in Authentication**: The API does not include authentication. For production:
   - Use a reverse proxy (nginx, Apache) with authentication
   - Implement API keys or OAuth
   - Use HTTPS/TLS encryption

2. **Request Limits**: Decision requests are schema-validated and bounded, but
   the API has no built-in authentication or rate limiting.

3. **External Deployments**: Network isolation, authentication, authorization,
   TLS, rate limits and operational monitoring remain the deployer's
   responsibility. Passing local tests is not deployment approval.

## Configuration

The AILLE engine configuration can be customized in `examples/rest_api_server.cpp`:

```cpp
AILLE::AILLEConfig config;
config.min_confidence_threshold = 0.40f;  // Minimum confidence (0.0-1.0)
config.min_models_required = 2;           // Minimum agreeing models
config.fallback_window_size = 100;        // Historical window for fallback
```

Rebuild after changes:
```bash
make rest_api_server
```

## Performance

No current REST latency or throughput guarantee is established by this
repository. Performance depends on hardware, request mix, configuration and
deployment topology; measure the intended workload before relying on it.

## Troubleshooting

### Port Already in Use

```
Error: Address already in use
```

**Solution:** Use a different port or stop the conflicting service
```bash
./rest_api_server 9000  # Use port 9000 instead
```

### Cannot Connect from Remote Machine

The default server is intentionally loopback-only. A remote binding is an
explicit deployment decision and must be paired with independently configured
network isolation and access controls; the server does not provide these.

### Compilation Errors

**Missing httplib.h:**
```bash
./setup_rest_api.sh
```

**C++17 support:**
```bash
# Update compiler
g++ --version  # Should be 7.0 or higher
```

## Dependencies

- **cpp-httplib**: Single-header HTTP library (MIT License)
  - Version: v0.14.3
  - Repository: https://github.com/yhirose/cpp-httplib

## License

The AILLE Framework is 100% open-source under the MIT License. See the repository `LICENSE` file for full terms.

The `cpp-httplib` dependency is distributed under the MIT License.

## Support

- 📧 **Email**: dfeen87@gmail.com
- 💼 **LinkedIn**: www.linkedin.com/in/don-michael-feeney-jr-908a96351

## See Also

- [AILLE Framework README](../../README.md)
- [AILLE Quick Start](../../QUICKSTART.md)
- [Example Usage](../../examples/)
