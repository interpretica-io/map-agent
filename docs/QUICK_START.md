# Multi-AP Environment

## Introduction

This will be a short version of how to setup a Multi-AP environment.

For more detailed information on UCI options and overgrasping READMEs, see
individual repositories at:

* [Map-agent](https://dev.iopsys.eu/iopsys/map-agent)
* [Map-controller](https://dev.iopsys.eu/iopsys/map-controller)
* [Ieee1905](https://dev.iopsys.eu/iopsys/ieee1905)

## Overview

The first chapter will show how to setup a singular device to be the 'master'
device in the network and prepare it for AP-Autoconfiguration and onboarding.

The second chapter will setup a repeater device which wil connect to it.

## Setting up Controller device

In this example, I will be setting up a smarthub3 with wl0 (5GHz) and wl1 (2.4GHz)

### Prerequisites

* Map-controller, map-agent and ieee1905 package installed
* IEEE1905 must be loaded with MAP extension, preferably set via config.
```
config ieee1905 'ieee1905'
	option enabled '1'
	option extension '1'
	list extmodule 'map'
```
* **** Mapagent config should *NOT* contain interfaces that will not be started, or
do not exist, at the time that mapagent is started. ****
* Mapcontroller has to have `registrar` set for bands it should configure
* Mapagent expects there to be one 'main' bridge in the network, which is
also used as an ieee1905 interface, set by uci option `al_bridge`.

#### Notes
* If ieee1905d is restarted during run time, mapagent and mapcontroller should
also be restarted.
* Only mapagent is expected to modify interfaces specified in mapagent config

### Setting up Mapagent

* Align wireless and mapagent default configuration

In this default setup we have one fronthaul on each radio, named wl0 and wl1 respectively

UCI Wireless excerpt:
```
config wifi-iface 'default_wl0'
	option device 'wl0'
	option network 'lan'
	option ifname 'wl0'
	option mode 'ap'
	option ssid 'iopsysWrt-TEST5'
	option encryption 'psk2'
	option key '1234567890'
	option wps '1'
	option wps_pushbutton '1'
	option ieee80211k '1'
	option ieee80211v '1'
	option bss_transition '1'
	option multi_ap '2'

config wifi-iface 'default_wl1'
	option device 'wl1'
	option network 'lan'
	option ifname 'wl1'
	option mode 'ap'
	option ssid 'iopsysWrt-TEST2'
	option encryption 'psk2'
	option key '1234567890'
	option wps '1'
	option wps_pushbutton '1'
	option ieee80211k '1'
	option ieee80211v '1'
	option bss_transition '1'
	option multi_ap '2'
```

Align mapagent:
```
config agent 'agent'
	option enabled '1'
	option debug '0'
	option profile '2'
	option brcm_setup '1'
	option al_bridge 'br-lan'
	option netdev 'wl'

config controller_select
	option local '1'
	option id 'auto'
	option probe_int '20'
	option retry_int '15'
	option autostart '1'

config fh-iface
	option ifname 'wl0'
	option band '5'
	option device 'wl0'

config fh-iface
	option ifname 'wl1'
	option band '2'
	option device 'wl1'
```

#### Notes
* `multi_ap` should be set on map-agent managed interfaces
* `brcm_setup` must be used for broadcom platform
* This default config will not support backhaul connections
* `wifi-radio` sections will be generated automatically if absent


### Setting up Mapcontroller

* Setup credentials
In this use case mapcontroller will be setup to provide one dedicated fronthaul
and one backhaul for every 2.4GHz radio and 5GHz radio on the configured device.

```
config controller 'controller'
	option enabled '1'
	option registrar '5 2'	    #bands on which wps registrar supported
	option debug '0'
	option al_bridge 'br-lan'

config vlan 'lan'
	option network 'lan'
	option id '1'

config fh-credentials
	option band '5'
	option ssid 'MAP-TEST-5GHz'
	option encryption 'psk2'
	option key '1234567890'
	option vlan '1'

config fh-credentials
	option band '2'
	option ssid 'MAP-TEST-2.4GHz'
	option encryption 'psk2'
	option key '1234567890'
	option vlan '1'

config bk-credentials
	option band '5'
	option ssid 'MAP-TEST-BH-5GHz'
	option encryption 'psk2'
	option key '1234567890'
	option multi_ap '1'
	option vlan '1'

config bk-credentials
	option band '2'
	option ssid 'MAP-TEST-BH-2.4GHz'
	option encryption 'psk2'
	option key '1234567890'
	option multi_ap '1'
	option vlan '1'
```


#### Notes
* **** Mapcontroller config `bk-credentials` should *NOT* be confused with `bk-iface`
of map-agent config. `bk-iface` will in the future be renamed. ****


### AP-Autoconfiguration

With these configurations at boot, AP-Autoconfig should automatically trigger.
However, if setup at runtime, ieee1905d should be started first.

1. ieee1905d &
2. mapcontroller -d &
3. mapagent -d &

Or via procd:

1. /etc/init.d/ieee1905 start
2. /etc/init.d/mapagent start
3. /etc/init.d/mapcontroller start

Order of mapagent and mapcontroller is not important, but by starting mapcontroller
first we will immediately trigger AP-Autoconfig upon mapagent start.

Config files after AP-Autoconfig:
```
root@iopsys:~# cat /etc/config/mapagent

config agent 'agent'
	option enabled '1'
	option debug '0'
	option profile '2'
	option brcm_setup '1'
	option al_bridge 'br-lan'
	option netdev 'wl'
	option controller_mac 'ee:6c:9a:52:b0:27'

config controller_select
	option local '1'
	option id 'auto'
	option probe_int '20'
	option retry_int '3'
	option autostart '1'

config wifi-radio
	option device 'wl0'
	option band '5'

config wifi-radio
	option device 'wl1'
	option band '2'

config fh-iface
	option ifname 'wl0'
	option band '5'
	option device 'wl0'
	option ssid 'MAP-TEST-5GHz'
	option key '1234567890'
	option encryption 'psk2+aes'
	option multi_ap '2'
	option vid '1'

config fh-iface
	option ifname 'wl0.1'
	option band '5'
	option device 'wl0'
	option ssid 'MAP-TEST-BH-5GHz'
	option key '1234567890'
	option encryption 'psk2+aes'
	option multi_ap '1'
	option disallow_bsta '0'
	option vid '1'

config fh-iface
	option ifname 'wl1'
	option band '2'
	option device 'wl1'
	option ssid 'MAP-TEST-2.4GHz'
	option key '1234567890'
	option encryption 'psk2+aes'
	option multi_ap '2'
	option vid '1'

config fh-iface
	option ifname 'wl1.1'
	option band '2'
	option device 'wl1'
	option ssid 'MAP-TEST-BH-2.4GHz'
	option key '1234567890'
	option encryption 'psk2+aes'
	option multi_ap '1'
	option disallow_bsta '0'
	option vid '1'

root@iopsys:~# cat /etc/config/wireless

config wifi-iface 'wl1_ap'
	option ifname 'wl1'
	option network 'lan'
	option ssid 'MAP-TEST-2.4GHz'
	option key '1234567890'
	option encryption 'psk2+aes'
	option mode 'ap'
	option device 'wl1'
	option multi_ap '2'
	option ieee80211k '1'
	option ieee80211v '1'
	option uuid 'cfa7df87-06a3-5daf-911f-ec6c9a52b027'
	option wps '1'
	option wps_pushbutton '1'
	option multi_ap_backhaul_ssid 'MAP-TEST-BH-2.4GHz'
	option multi_ap_backhaul_key '1234567890'

config wifi-iface 'wl1_1_ap'
	option ifname 'wl1.1'
	option network 'lan'
	option ssid 'MAP-TEST-BH-2.4GHz'
	option key '1234567890'
	option encryption 'psk2+aes'
	option mode 'ap'
	option device 'wl1'
	option multi_ap '1'
	option ieee80211k '1'
	option ieee80211v '1'
	option uuid 'cfa7df87-06a3-5daf-911f-ec6c9a52b027'
	option hidden '1'

config wifi-iface 'wl0_ap'
	option ifname 'wl0'
	option network 'lan'
	option ssid 'MAP-TEST-5GHz'
	option key '1234567890'
	option encryption 'psk2+aes'
	option mode 'ap'
	option device 'wl0'
	option multi_ap '2'
	option ieee80211k '1'
	option ieee80211v '1'
	option uuid 'cfa7df87-06a3-5daf-911f-ec6c9a52b027'
	option wps '1'
	option wps_pushbutton '1'
	option multi_ap_backhaul_ssid 'MAP-TEST-BH-5GHz'
	option multi_ap_backhaul_key '1234567890'

config wifi-iface 'wl0_1_ap'
	option ifname 'wl0.1'
	option network 'lan'
	option ssid 'MAP-TEST-BH-5GHz'
	option key '1234567890'
	option encryption 'psk2+aes'
	option mode 'ap'
	option device 'wl0'
	option multi_ap '1'
	option ieee80211k '1'
	option ieee80211v '1'
	option uuid 'cfa7df87-06a3-5daf-911f-ec6c9a52b027'
	option hidden '1'

config wifi-device 'wl0'
	option type 'mac80211'
	option channel '36'
	option hwmode '11a'
	option country 'DE'
	option htmode 'HE80'
	option apsta '0'
	option phy 'phy0'

config wifi-device 'wl1'
	option type 'mac80211'
	option channel '11'
	option hwmode '11g'
	option country 'DE'
	option htmode 'HE20'
	option apsta '0'
	option phy 'phy1'
```

#### Notes
* For extra debug:
	* provide `-dd` to ieee1905
	* provide `-vvvv` to mapagent and/or mapcontroller
* To re-trigger a *FRESH* AP-Autoconfig, mapagent can be restarted at any given
time. However, multiple triggers are available at runtime by mapagent, see
map-agent README for more info.

### AP-Autoconfig Renew

To trigger AP-Autoconfig Renew, credentials in /etc/config/mapcontroller must
differ from the config loaded in memory by mapcontroller *AND* mapcontroller
must receive `SIGHUP`.

A `SIGUHP` can be triggered via preferred method, i.e.:
* `kill -1 \`pidof mapcontroller\``
* `ubus call uci commit '{"config":"mapcontroller"}'` which will trigger an init.d hook.

Some example steps:
```
root@iopsys:~# uci set mapcontroller.@bk-credentials[1].ssid="MAP-NEW-BH-2.4GHz"
root@iopsys:~# uci commit mapcontroller
root@iopsys:~# ubus call uci commit '{"config":"mapcontroller"}'
root@iopsys:~# sleep 10
root@iopsys:~# wlctl -i wl1.1 status | grep SSID
SSID: "MAP-NEW-BH-2.4GHz"
BSSID: 0E:10:00:00:00:04	Capability: ESS ShortPre ShortSlot RRM
```

## Setting up Repeater Device

In this example, I will be setting up a disc with wl0 (5GHz), wl1 (2.4GHz) and
wl2 (5GHz).

### Prerequisites

* Map-agent and ieee1905 package installed
* IEEE1905 must be loaded with MAP extension, preferably set via config.
```
config ieee1905 'ieee1905'
	option enabled '1'
	option extension '1'
	list extmodule 'map'
```
* **** Mapagent config should *NOT* contain interfaces that will not be started, or
do not exist, at the time that mapagent is started. ****
* Mapagent expects there to be one 'main' bridge in the network, which is
also used as an ieee1905 interface, set by uci option `al_bridge`.
* If wireless connection is to be used, a backhaul STA interface *MUST* be
present on a radio with the same band and channel range as the controller device.
* **** Any backhaul STA interface *MUST* be the first interface on the radio. ****
* For the backhaul STA radio `apsta` option should be set in the wireless
configuration for the radio.
```
config wifi-device 'wl2'
	option type 'mac80211'
	option channel '36'
	option hwmode '11a'
	option country 'DE'
	option htmode 'HE80'
	option apsta '1'
	option phy 'phy2'
```

#### Notes
* If ieee1905d is restarted during run time, mapagent and mapcontroller should
also be restarted.
* Only mapagent is expected to modify interfaces specified in mapagent config


### Setting up Mapagent

* Align wireless and mapagent default configuration

In this default setup we have one fronthaul on each radio, named wl0 and wl1
respectively and one backhaul STA on wl2.

UCI Wireless excerpt:
```
config wifi-iface 'default_wl0'
	option device 'wl0'
	option network 'lan'
	option ifname 'wl0'
	option mode 'ap'
	option ssid 'iopsysWrt-TEST5'
	option encryption 'psk2'
	option key '1234567890'
	option wps '1'
	option wps_pushbutton '1'
	option ieee80211k '1'
	option ieee80211v '1'
	option bss_transition '1'
	option multi_ap '2'

config wifi-iface 'default_wl1'
	option device 'wl1'
	option network 'lan'
	option ifname 'wl1'
	option mode 'ap'
	option ssid 'iopsysWrt-TEST2'
	option encryption 'psk2'
	option key '1234567890'
	option wps '1'
	option wps_pushbutton '1'
	option ieee80211k '1'
	option ieee80211v '1'
	option bss_transition '1'
	option multi_ap '2'

config wifi-iface 'default_sta_wl2'
	option device 'wl2'
	option mode 'sta'
	option ifname 'wl2'
	option multi_ap '1'
	option disabled '0'
```

Align mapagent:
```
config agent 'agent'
	option enabled '1'
	option debug '0'
	option profile '2'
	option brcm_setup '1'
	option al_bridge 'br-lan'
	option netdev 'wl'

config controller_select
	option local '0'
	option id 'auto'
	option probe_int '20'
	option retry_int '15'
	option autostart '0'

config fh-iface
	option ifname 'wl0'
	option band '5'
	option device 'wl0'

config fh-iface
	option ifname 'wl1'
	option band '2'
	option device 'wl1'

config wifi-radio
	option device 'wl2'
	option band '5'
	option dedicated_backhaul '1'

config bk-iface
	option ifname 'wl2'
	option band '5'
	option device 'wl2'
```

#### Notes

* Mapagent will never overwrite bsta interfaces during AP-Autoconfig
* With `dedicated_backhaul` set on the radio, AP-Autoconfiguration will not
take place on this radio (optional).

### Onboarding

To trigger onboarding, WPS must be triggered with registrar role (default) on
controller node (smarthub3), on the autoconfigured fronthaul:

* `ubus call wifi.wps start '{"ifname":"wl0"}'`

On the repeater (disc), WPS must be started on the bsta interface, with the
enrollee role, as well as providing the multiap IE, this is done by using the
`bsta role`.

* `ubus call wifi.wps start '{"ifname":"wl2"}'`

Once the credential exchange is complete you will see a ubus event published
on the repeater side:

```
{ "wps_credentials": {"ifname":"wl0","encryption":"psk2", "ssid":"MAP-TEST-BH-5GHz","key":"1234567890" }}
```

After some time you should see wl2 added to the main bridge and receive an IP.

### AP-Autoconfig

AP-Autoconfig will take place within, usually 30 seconds, after receiving the WPS
credentials, but this may depend on probe_int.

### AP-Autoconfig Renew

Works the same way as a singular device, as AP-Autoconfig Renew is relayed multicast.

### Dynamic Backhaul/Loop Detection

Only one backhaul should be active at any given time, on a device that is already
onboarded, plugging an ethernet cable will dynamically swap to that link. Similarily,
unplugging it will automatically enable the wireless backhaul again.

### Controller Discovery

For controller discovery, see map-agent README.
