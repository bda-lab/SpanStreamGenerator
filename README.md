
# CDR Data Generator

This C program generates synthetic Call Detail Records (CDR) data with bi-directional and mono-directional signal information, simulating telecom call events.

## Features

- Generates three types of output files:
  - **Bi signal data** (call start/end events)
  - **Mono signal data** (tower handoffs during calls)
  - **Mono signal data** (call start/ end events)
- Configurable parameters:
  - Throughput (events per second)
  - Number of iterations
  - Maximum call duration threshold

- Tower handoff simulation during calls
- Timestamp management with millisecond precision

## Prerequisites

- GCC compiler
- Linux environment (uses POSIX functions)
- Basic C development tools

## Compilation

To compile the program:

```bash
gcc stream.c -o cdr_generator -lm
```

> The `-lm` flag links the math library required for the normal distribution calculation.

## Execution

Run the compiled program:

```bash
./cdr_generator
```

The program will prompt you for three inputs:

- **Throughput**: Number of events (calls) to generate per second
- **Iterations**: Number of seconds worth of data to generate
- **Threshold**: Maximum call duration in seconds (controls call length distribution)

### Example Input

```text
Enter throughput (number of events per second): 100
Enter number of iterations: 60
Enter threshold (maximum call duration in seconds): 300
```

This would generate 60 seconds of data (60 files) with 100 calls per second, with calls lasting up to 300 seconds.

## Output Files

The program creates several directories and files.

### Directory Structure

- `bi_signal_data/` - Contains call start and end events
  - Files named with timestamps (`YYYYMMDDHHMMSS.csv`)
  - Each file contains either call start (Event Type 0) or end (Event Type 1) records
- `mono_signal_stream2/` - Contains tower handoff information during calls
  - Files named with timestamps (`YYYYMMDDHHMMSS.csv`)
  - Each record shows a tower association during part of a call
- `mono_signal_stream1/` - Contains complete call records for each iteration
  - Files named as `iteration_YYYYMMDDHHMMSS.csv`
  - Each file contains all calls generated in that iteration (second)


### File Formats

#### Bi-signal Call Files

```
Unique ID,Event Type,Calling Party,Called Party,Timestamp,Disposition,IMEI
1001,0,9123456789,9876543210,20230515143045000,connected,123456789012345
1001,1,9123456789,9876543210,20230515143048000,connected,123456789012345
```

#### Mono-signal Tower Stream Files

```
Unique ID,Tower,Start Timestamp,End Timestamp
1001,T3,20230515143045000,20230515143046000
1001,T5,20230515143046000,20230515143048000
```

#### Iteration Files(Mono singal)

```
Unique ID,Calling Party,Called Party,Start Time,End Time,Duration (sec),Disposition,IMEI
1001,9123456789,9876543210,20230515143045000,20230515143048000,3,connected,123456789012345
```

## Notes

- The program uses the current system time as the base for generating timestamps.
- Call durations follow a normal distribution centered around half of the threshold value.
- Tower handoffs are simulated during calls, with more handoffs for longer calls.
- All output directories are created automatically if they don't exist.
- The maximum throughput is limited by `MAX_EVENTS` (currently set to 1000).

## Cleanup

To remove all generated files and directories:

```bash
rm -rf bi_signal_data/ mono_signal_stream1/ mono_signal_stream2/ bi_file_names.txt file_names.txt

```


## Database Schema

The generated CDR data is compatible with the following database tables:

### CallRecords Table
```sql
CREATE TABLE CallRecords (
    UniqueID BIGINT PRIMARY KEY,
    CallingParty VARCHAR(15),
    CalledParty VARCHAR(15),
    StartTime BIGINT,  -- Using BIGINT for high-precision timestamp (e.g., 20250428120437002)
    EndTime BIGINT,
    DurationSec INT,
    Disposition VARCHAR(20),
    IMEI VARCHAR(20)
);
```

### TowerSignals Table
```sql
CREATE TABLE TowerSignals (
    UniqueID BIGINT,  -- Foreign key from CallRecords
    Tower VARCHAR(10),
    StartTimestamp BIGINT,
    EndTimestamp BIGINT,
);
```

These tables can be used to import the generated CDR data for further analysis, visualization, or monitoring.


# Data Loading Script

A C program (`loadToDb.c`) is provided to automate loading `.csv` files into the MySQL database using the `LOAD DATA LOCAL INFILE` command.

## Sample `loadToDb.c` Usage

**Always show details**

```bash
gcc loadToDb.c -o loadToDb -lmysqlclient
./loadToDb

```

This script loads:

Files from mono_signal_stream1/ into the CallRecords table.

Files from mono_signal_stream2/ into the TowerSignals table.

    Ensure you change the MySQL credentials (HOST, USER, PASS, and DB) in the C source code according to your local setup.


## Customization

You can modify the following constants in the code:

- `MAX_EVENTS`: Maximum allowed throughput
- Tower range (currently T1–T10)
- IMEI number range
- Phone number range (currently 9000000000–9999999999)

## Note
 
The functionality of the file stream_updated.c file is exactly the same as stream.c, the only difference is that in stream_updated.c 
we have timestamps stored in big int data type instead of char arrays.