#! /usr/bin/env python3

import random
import time
import math
import argparse
from datetime import datetime, timedelta
import csv

MAX_EVENTS = 1000
# Bi-signal: a spanning event is represented by 2 point-based events (START and STOP)
BI_SIGNAL_FILE = "bi_signal.csv"
MONO_SIGNAL_FILE = "mono_signal.csv"
TOWER_SIGNAL_FILE = "tower_signal.csv"
DISPOSITIONS = ["connected", "busy", "failed", "connected"]


def get_random(min_val, max_val):
    return random.randint(min_val, max_val)


def get_random_disposition():
    return random.choice(DISPOSITIONS)


def normal_distribution_call_duration(threshold):
    if threshold <= 0:
        return 0
    mean = threshold / 2.0
    stddev = threshold / 4.0
    while True:
        u1 = random.random()
        u2 = random.random()
        z = math.sqrt(-2.0 * math.log(u1)) * math.cos(2 * math.pi * u2)
        value = mean + z * stddev
        if 1 <= value <= threshold:
            return int(value)


def save_tower_signal(mono_writer, unique_id, tower, start_timestamp, end_timestamp):
    mono_writer.writerow([unique_id, tower, start_timestamp, end_timestamp])


def is_unique(arr, num):
    return num not in arr


def add_time(timestamp, interval_seconds):
    dt = datetime.strptime(timestamp, "%Y%m%d%H%M%S%f")
    dt += timedelta(seconds=interval_seconds)
    ms = random.randint(0, 999)
    return dt.strftime("%Y%m%d%H%M%S") + f"{ms:03d}"


def generate_tower_signal(mono_writer, data):
    # ??? call_duration is used to determine the number of towers
    num_towers = get_random(1, min(data["call_duration"], 10) if data["call_duration"] > 0 else 1)
    intervals = []

    for _ in range(num_towers - 1):
        while True:
            rand_num = get_random(1, data["call_duration"] - 1)
            if is_unique(intervals, rand_num):
                intervals.append(rand_num)
                break

    intervals.append(data["call_duration"])
    intervals.sort()

    cur_start = data["start_timestamp"]
    for i in range(num_towers):
        tower = f"T{get_random(1, 10)}"
        end = add_time(data["start_timestamp"], intervals[i])
        save_tower_signal(mono_writer, data["unique_id"], tower, cur_start, end)
        cur_start = end


def save_mono_signal(mono_writer, data):
    # mono_writer.writerow(["unique id", "start_ts", "end_ts", "caller", "callee", "disposition", "imei"])
    mono_writer.writerow([
        data["unique_id"],
        data["start_timestamp"],
        data["end_timestamp"],
        data["calling_party"],
        data["called_party"],
        data["disposition"],
        data["imei"]
])

def save_bi_signal(bi_writer, data):
    def write_bi_event(event_type):
        bi_writer.writerow([
            data["unique_id"], event_type, data["calling_party"],
            data["called_party"],
            data["start_timestamp"] if event_type == 0 else data["end_timestamp"],
            data["disposition"], data["imei"]
        ])
    write_bi_event(0)
    write_bi_event(1)

def save_iteration_data(mono_writer, bi_writer, tower_writer, iteration, throughput, base_time, threshold):
    # An iteration is taking place in 1 second
    records = []

    # Records will be an array of "throughput" items
    # Each item represents a call: disposition, start/end_timestamp, call_durationcalling/called/imei
    for i in range(throughput):
        data = {}
        end_millis = get_random(0, 999)
        end_time = datetime.fromtimestamp(base_time).replace(microsecond=end_millis * 1000)
        data["end_timestamp"] = end_time.strftime("%Y%m%d%H%M%S") + f"{end_millis:03d}"
        data["disposition"] = get_random_disposition()

        if data["disposition"] in ["busy", "failed"]:
            data["call_duration"] = 0
        else:
            data["call_duration"] = normal_distribution_call_duration(threshold)

        start_time = datetime.fromtimestamp(base_time - data["call_duration"])
        start_millis = get_random(1, end_millis if end_millis > 0 else 1)
        if data["call_duration"] == 0:
            start_millis = end_millis

        data["start_timestamp"] = start_time.strftime("%Y%m%d%H%M%S") + f"{start_millis:03d}"
        data["calling_party"] = 9000000000 + get_random(0, 999999999)
        data["called_party"] = 9000000000 + get_random(0, 999999999)
        data["imei"] = 100000000 + get_random(0, 9999999)
        data["unique_id"] = iteration * 1000 + i + 1
        records.append(data)

    records.sort(key=lambda x: x["end_timestamp"])

    for i, data in enumerate(records):
        save_bi_signal(bi_writer, data)
        save_mono_signal(mono_writer, data)
        generate_tower_signal(tower_writer, data)

def main():
    parser = argparse.ArgumentParser(description="Simulate call signal data and save to CSV.")
    parser.add_argument("throughput", type=int, help=f"Number of events per second (max {MAX_EVENTS})")
    parser.add_argument("iterations", type=int, help="Number of iterations (generated files)")
    parser.add_argument("threshold", type=int, help="Maximum call duration in seconds")
    args = parser.parse_args()

    throughput = args.throughput
    iterations = args.iterations
    threshold = args.threshold

    if throughput > MAX_EVENTS:
        print(f"Throughput exceeds maximum allowed ({MAX_EVENTS}). Aborting.")
        return

    current_time = int(time.time())

    with (open(MONO_SIGNAL_FILE, 'w') as mono_file,
          open(BI_SIGNAL_FILE, 'w') as bi_file,
          open(TOWER_SIGNAL_FILE, 'w') as tower_file):
        tower_writer = csv.writer(tower_file)
        tower_writer.writerow(["unique_id", "tower", "start_ts", "end_ts"])
        mono_writer = csv.writer(mono_file)
        mono_writer.writerow(["unique id", "start_ts", "end_ts", "caller", "callee", "disposition", "imei"])
        bi_writer = csv.writer(bi_file)
        bi_writer.writerow(["unique_id", "event_type", "caller", "callee", "timestamp", "disposition", "imei"])


        for i in range(iterations):
            save_iteration_data(mono_writer, bi_writer, tower_writer,
                                i + 1, throughput, current_time + i, threshold)
            print(".", end='', flush=True)
    print()

if __name__ == "__main__":
    main()
