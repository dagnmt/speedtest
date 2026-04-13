# Internet Speed Test Tool (C)

A command-line application written in C that measures internet **download and upload speed**, detects user location, and selects the **best available server** automatically from the given list.

This project was developed as part of a networking/programming assignment and demonstrates practical usage of:

* `libcurl` (HTTP requests & data transfer)
* `cJSON` (JSON parsing)
* `getopt` (CLI argument parsing)

## Features

* Measure download speed (Mbps) using HTTP transfers
* Measure upload speed (Mbps) via POST requests
* Detect user location (country) using external API
* Automatically select the best server based on latency and location
* Run fully automated speed test
* Execute individual actions via CLI arguments

## How It Works

1. Loads a list of test servers from a JSON file
2. Detects user's country using public API
3. Filters servers by location
4. Measures latency to find the fastest server
5. Performs:
   * Download test (data fetch)
   * Upload test (data POST)
6. Calculates speed in **Megabits per second (Mbps)**

## Technologies Used

* C (GCC)
* libcurl
* cJSON
* getopt

## Installation

### Requirements

* GCC compiler
* libcurl
* cJSON

### Build

```bash
make
```

### Run

```bash
make run ARGS="[OPTIONS]"
```

## Usage

| Option      | Description                                                      |
| ----------- | ---------------------------------------------------------------- |
| `-d <host>` | Run download speed test                                          |
| `-u <host>` | Run upload speed test                                            |
| `-b`        | Find and print the best server based on users current location   |
| `-l`        | Find and print users current location                            |
| `-a`        | Run fully automated test                                         |

## Examples

Run full test:
```bash
make run ARGS="-a"
```

## Output Example

```
--- Test Results ---
Your location: Lithuania
Best server: speedtest.server.com
Download speed: 85.23 Mbps
Upload speed: 32.11 Mbps
```

## Notes

* Some servers in the provided list may be unavailable
