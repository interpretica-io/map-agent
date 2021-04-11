# MAP Agent

Multi-AP Agent

## uBus

```
root@iopsys:~# ubus -v list map.agent
'map.agent' @6d619bde
        "apconfig":{"band":"Integer"}
        "steer_policy":{"vif":"String","rule":"String","order":"String"}
        "steer":{"vif":"String","type":"String","sta":"String","to_bss":"Array","optime":"Integer"}
        "assoc_control":{"vif":"String","sta":"String","enable":"Boolean","time":"Integer"}
        "cmd":{"id":"Integer","data":"String"}
        "cmd_async":{"id":"Integer","data":"String"}
        "status":{}
```

```
root@iopsys:~# ubus call map.agent status
{
        "fronthaul": [
                {
                        "name": "wl0",
                        "bssid": "ec:6c:9a:79:fc:11",
                        "ssid": "MAP-EC6C9A79FCA8-5GHz",
                        "channel": 135,
                        "load": 0,
                        "neighbor": [

                        ],
                        "stations": [

                        ]
                },
                {
                        "name": "wl0.1",
                        "bssid": "ee:6c:9a:79:fc:12",
                        "ssid": "MAP-EC6C9A79FCA8-BH-5GHz",
                        "channel": 135,
                        "load": 0,
                        "neighbor": [

                        ],
                        "stations": [
                                {
                                        "addr": "ec:6c:9a:52:ae:0a",
                                        "rssi": -44,
                                        "bcnreport_capable": 0,
                                        "btmreq_steers": 0,
                                        "legacy_steers": 0,
                                        "neighbor": [

                                        ]
                                }
                        ]
                },
                {
                        "name": "wl1",
                        "bssid": "ec:6c:9a:79:fc:22",
                        "ssid": "MAP-EC6C9A79FCA8-2.4GHz",
                        "channel": 135,
                        "load": 0,
                        "neighbor": [

                        ],
                        "stations": [

                        ]
                },
                {
                        "name": "wl1.1",
                        "bssid": "ee:6c:9a:79:fc:23",
                        "ssid": "MAP-EC6C9A79FCA8-BH-2.4GHz",
                        "channel": 135,
                        "load": 0,
                        "neighbor": [

                        ],
                        "stations": [

                        ]
                }
        ]
}
```
