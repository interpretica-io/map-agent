<tbody>
  <tr>
    <td colspan="2">
      <div style="font-weight: bold">mapagent</div>
      <table style="width:100%">
        <tbody>
          <tr>
            <td>
              <div style="font-weight: bold; font-size: 14px">section</div>
            </td>
            <td>
              <div style="font-weight: bold; font-size: 14px">required</div>
            </td>
            <td>
              <div style="font-weight: bold; font-size: 14px">description</div>
            </td>
            <td>
              <div style="font-weight: bold; font-size: 14px">multi</div>
            </td>
            <td>
              <div style="font-weight: bold; font-size: 14px">options</div>
            </td>
          </tr>
          <tr>
            <td class="td_row_even">
              <div class="td_row_even">agent</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">yes</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">Mapagent daemon Configuration</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">false</div>
            </td>
            <td class="td_row_even">
              <table style="width:100%">
                <tbody>
                  <tr>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">name</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">type</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">required</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">default</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">description</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">enabled</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">true</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Enables mapagent daemon</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">debug</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">0</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Mapagent debug level</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">profile</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">2</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Currently unused</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">brcm_setup</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">boolean</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">false</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">For broadcom platforms, mapagent is responsible for adding the wds interface to the bridge</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">al_bridge</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">br-lan</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">The bridge which the wds interface will be attached to.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">ifprefix</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">wl if brcm_setup is set, else wlan</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">The interface names that will be created by mapagent are using the specified netdev. Netdev supports a variety of formats, using % as an identifier</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">netdev</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">wl if brcm_setup is set, else wlan</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Old/alternate (to be deprecated) option to ifprefix.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">controller_macaddr</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd"></div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Will be set at runtime by mapagent</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">island_prevention</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">false</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Enable or disables the island prevention feature. Must additionally be compile-time selected</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">resend_num</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">0</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Number of retry attempts for CMDUs which expect a response if none is received</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">dyn_cntlr_sync</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">false</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Allow map-agent to sync its local controller config (if any) using HLD messages</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">dynbh</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">boolean</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">true</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Enable or disable dynamic backhaul Ethernet management. Must additionally be compile-time selected</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">eth_onboards_wifi_bhs</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">boolean</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">false</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Automatically configure backhaul stations based on received bBSS credentials upon AP-Autoconfiguration</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">ap_follow_sta_dfs</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">false</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">If backhaul STA connects to a channel/bandwidth which has not cleared DFS, it will disconnect and reconnect over any lower priority backhaul STA (if available). It will perform a fresh CAC and reconnect once complete. Recommended for mac80211 based platforms.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">guest_isolation</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">boolean</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">false</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Isolate guests-to-guest traffic in the case of traffic separation is enabled.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">scan_on_boot_only</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">false</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Perform scan at map-agent start-up. Disallow fresh scan on request.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">chan_ch_relay_mcast</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">boolean</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">false</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Send Operating Channel Report messages as relayed multicast.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">extplugin</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">list</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Name of extension to be loaded to map-agent, which may i.e. overload CMDU handling.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">hide_backhaul_bss</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">boolean</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">false</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">If set, will not set 'hidden' option for backhaul BSS' when writing to the wireless config.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">backhaul_override</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">false</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Override backhaul configuration for controller initiated backhaul steering</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">off_channel_monitor</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">boolean</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">false</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Enable off-channel monitoring</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">partial_wifi_reload</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">false</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Enable partial WiFi reload. When enabled (requires CHECK_PARTIAL_WIFI_RELOAD compile flag), only reload specific WiFi parameters (SSID, PSK) instead of full reload for AP autoconfiguration changes</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">mld_ap_prefix</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">mld</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Prefix for MLD AP interface names</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">mld_sta_prefix</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">mld</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Prefix for MLD STA interface names</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">assoc_ctrl_file</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">/etc/multiap/assoc_ctrl.json</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Path to the JSON file the agent uses to persist STA Association Control state for its local BSSIDs.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">backhaul_monitor</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">false</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Enable L3 connectivity check after backhaul STA connects. Must be compile-time enabled with BACKHAUL_MONITOR flag.</div>
                    </td>
                  </tr>
                </tbody>
              </table>
            </td>
          </tr>
          <tr>
            <td class="td_row_odd">
              <div class="td_row_odd">dynamic_backhaul</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">no</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">Options to manage dynamic backhaul functionality</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">false</div>
            </td>
            <td class="td_row_odd">
              <table style="width:100%">
                <tbody>
                  <tr>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">name</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">type</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">required</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">default</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">description</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">missing_bh_timer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">60</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Time after lost backhaul connection at which agent will start scanning on all backhaul stations</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">missing_bh_reconfig_timer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">300</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Time after lost backhaul connection at which agent will allow backhaul stations to find a new bBSS to connect to, clearing previously set BSSID options from configurations</div>
                    </td>
                  </tr>
                </tbody>
              </table>
            </td>
          </tr>
          <tr>
            <td class="td_row_even">
              <div class="td_row_even">controller_select</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">no</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">Configure controller selection parameters</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">false</div>
            </td>
            <td class="td_row_even">
              <table style="width:100%">
                <tbody>
                  <tr>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">name</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">type</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">required</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">default</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">description</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">local</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">false</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Enforce local controller. If set, the device will not be configurable by a non-local controller. If set, it also enables autostart</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">mode</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">auto</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Controller selection mode for persistent controller feature. Possible values: 'auto', 'disabled', 'controller'</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">id</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">auto</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Lock mapagent to a specific controller AL-ID. NOT YET IMPLEMENTED</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">probe_int</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">20</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">The interval at which AP-Autoconfig Search (discovery) will be sent</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">retry_int</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">15</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">After these many failed attempts mapagent infers no controller is active and accordingly takes next action</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">autostart</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">boolean</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">true</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">When this is set to true, the agent will try to start the controller after not finding one in the network.</div>
                    </td>
                  </tr>
                </tbody>
              </table>
            </td>
          </tr>
          <tr>
            <td class="td_row_odd">
              <div class="td_row_odd">radio</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">yes</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">Represents a radio. Also contains radio specific policies</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">true</div>
            </td>
            <td class="td_row_odd">
              <table style="width:100%">
                <tbody>
                  <tr>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">name</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">type</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">required</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">default</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">description</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">device</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">yes</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Radio name</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">band</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">yes</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd"></div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Band on which the radio operates</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">encryption</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">list</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">sae-mixed, sae, psk2, none, psk-mixed, psk, wpa, wpa2</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Encryptions supported. Sent with WSC M1 meta data.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">onboarded</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">boolean</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">false</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Set by mapagent if the radio has been onboarded (credentials received)</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">dedicated_backhaul</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">false</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">This radio will not be configured with fronthaul interfaces</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">steer_policy</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">0</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Steer policy to be used. 0 = Agent Initiated Steering Disallowed, 1 = Agent Initiated RCPI-based Steering Mandated, 2 = Agent Initiated RCPI-based Steering Allowed</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">util_threshold</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">0</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Indicate utilization threshold used for agent-initiated steering</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">rcpi_threshold</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">86</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Indicate RCPI threshold used for agent-initiated steering. Defaults to 86 for 5GHz and 70 for 2.4GHz</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">report_rcpi_threshold</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">96</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">RCPI threshold at which the agent will start sending unsolicited metric reporting to controller. 0 means do not report. Defaults to 96 for 5GHz and 80 for 2.4GHz</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">include_sta_stats</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">boolean</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">false</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Include STA Traffic Stats TLV in AP Metrics Response</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">include_sta_metric</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">false</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Include Associated STA Link Metrics TLV in AP Metrics Response</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">include_wifi6_sta_status</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">boolean</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">false</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">include Associated Wi-Fi 6 STA Status Report TLV in the AP metrics response.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">rcpi_hysteresis_margin</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">0</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">STA Metrics Reporting RCPI Hysteresis Margin Override. This field is coded as an unsigned integer in units of decibels (dB).</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">report_util_threshold</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">0</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Utilization threshold at which the agent will start sending unsolicited metric reporting to controller. 0 means do not report</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">ifprefix</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Interface name prefix pattern for this radio. Supports patterns with '%' placeholder (e.g., 'wl%', 'ra%', 'wlan%_') for interface name generation</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">punct_bitmap</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd"></div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">WiFi 7 preamble puncturing bitmap. 4-character hex string where each bit represents a 20MHz subchannel: bit 0 = punctured (disabled), bit 1 = active. LSB maps to lowest frequency subchannel. Examples for 80MHz: 'FFFF' = no puncturing, 'FFFE' = lowest 20MHz punctured, 'FFF7' = highest 20MHz punctured</div>
                    </td>
                  </tr>
                </tbody>
              </table>
            </td>
          </tr>
          <tr>
            <td class="td_row_even">
              <div class="td_row_even">bsta</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">no</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">Represents a backhaul station interface</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">true</div>
            </td>
            <td class="td_row_even">
              <table style="width:100%">
                <tbody>
                  <tr>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">name</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">type</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">required</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">default</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">description</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">ifname</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">yes</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Interface name of backhaul station interface</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">device</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">yes</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd"></div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Radio on which the interface is operating</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">band</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">yes</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Frequency of the interface</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">enabled</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">null</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">An option used by map-agent to maintain which backhaul STAs should be enabled upon dynamic backhaul link upgrade</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">onboarded</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">false</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Whether WPS credentials have successfully been received over the interface</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">ssid</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">null</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">SSID provided with the WPS M8 credentials, will be used for the backhaul connection</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">key</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">null</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Key provided with the WPS M8 credentials, will be used for the backhaul connection</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">encryption</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">null</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Encryption provided with the WPS m8 credentials, will be used for the backhaul connection</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">bssid</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">null</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">BSSID to which the connection occured</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">priority</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">2</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Priority of the backhaul with respect to other backhaul STAs. The lower the better.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">is_mld</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">false</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Indicates whether this is the netdev</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">mld_id</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">0</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Indiciates whether the interface is a part of an MLD. The value maps towards the ID of the mld section, if present.</div>
                    </td>
                  </tr>
                </tbody>
              </table>
            </td>
          </tr>
          <tr>
            <td class="td_row_odd">
              <div class="td_row_odd">ap</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">no</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">An AP interface (front or backhaul)</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">true</div>
            </td>
            <td class="td_row_odd">
              <table style="width:100%">
                <tbody>
                  <tr>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">name</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">type</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">required</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">default</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">description</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">ifname</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">yes</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Interface name</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">band</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">yes</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd"></div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Frequency on which the interface operates</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">device</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">yes</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Radio of which the interface belongs</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">btm_retry</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">3</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Number of BTM request retries</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">btm_retry_secs</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">5</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Time in seconds between BTM retries</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">assoc_ctrl_secs</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">60</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Duration in seconds for association control</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">ssid</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">SSID of the interface</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">key</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd"></div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Password to the SSID</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">encryption</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Encryption for the SSID</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">enabled</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">boolean</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">true</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Whether the AP should be enabled. If vendor extensions are compiled in enabled=0 maps to disabled=1 in wireless config.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">vid</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">1</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">VLAN ID tag handled by this interface</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">type</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd"></div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Human readable interface type. Backhaul (multi_ap=1), fronthaul (multi_ap=2) or combined (multi_ap=3)</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">disallow_bsta_profile</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">list</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Disallow backhaul station connections of a certain profile.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">disallow_assoc</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">boolean</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">false</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Disallow association to this AP</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">mld_id</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">0</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Indiciates whether the interface is a part of an MLD. The value maps towards the ID of the mld section, if present.</div>
                    </td>
                  </tr>
                </tbody>
              </table>
            </td>
          </tr>
          <tr>
            <td class="td_row_even">
              <div class="td_row_even">policy</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">no</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">Policy configuration values as provided by mapcontroller</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">false</div>
            </td>
            <td class="td_row_even">
              <table style="width:100%">
                <tbody>
                  <tr>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">name</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">type</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">required</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">default</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">description</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">report_interval</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">0</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">The interval at which AP Metrics shall be reported. Provided by report_metric_periodic from mapcontroller.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">pvid</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">0</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Primary VLAN ID</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">pcp_default</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">0</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">PCP for primary VLAN ID</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">report_scan</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd"></div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Reporting of independent channel scans.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">report_sta_assocfails</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Whether the agent should report association fails to the mapcontroller.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">report_sta_assocfails_rate</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd"></div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Maximum reported failed association attempts per minute.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">steer_exclude</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">list</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Do not try to steer STA of specified mac address by any means.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">steer_exclude_btm</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">list</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd"></div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Do not try to steer STA of specified macaddress by BTM request.</div>
                    </td>
                  </tr>
                </tbody>
              </table>
            </td>
          </tr>
          <tr>
            <td class="td_row_odd">
              <div class="td_row_odd">opclass</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">no</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">Channel preference for a certain operation class</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">true</div>
            </td>
            <td class="td_row_odd">
              <table style="width:100%">
                <tbody>
                  <tr>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">name</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">type</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">required</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">default</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">description</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">opclassid</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">yes</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">0</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">The operating class to which the preference applies</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">preference</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">yes</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">15</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">The preference of the provided channels, 15 is best, 0 is lowest</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">radio</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">yes</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">The radio on which the channels are managed</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">channel</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">list</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">yes</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd"></div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Channels to which the preference applies</div>
                    </td>
                  </tr>
                </tbody>
              </table>
            </td>
          </tr>
          <tr>
            <td class="td_row_even">
              <div class="td_row_even">dpp_chirp</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">no</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">DPP Chirping configuration</div>
            </td>
            <td class="td_row_even">
              <div class="td_row_even">true</div>
            </td>
            <td class="td_row_even">
              <table style="width:100%">
                <tbody>
                  <tr>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">name</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">type</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">required</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">default</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">description</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">device</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">The radio that the interface belongs to.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">band</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">integer</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">0</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Band of the interface to chirp on (2/5/6)</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">ifname</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">yes</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Interface name of the backhaul station interface.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">channel</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">list</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">yes</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd"></div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Channel on which to chirp on. If multiple list entries, it will iterate through these channels at the interval provided as the chirp interval.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">chirp_interval</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">10</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">The interval at which to send DPP chirp messages.</div>
                    </td>
                  </tr>
                </tbody>
              </table>
            </td>
          </tr>
          <tr>
            <td class="td_row_odd">
              <div class="td_row_odd">mld</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">no</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">Section storing MLD credentials.</div>
            </td>
            <td class="td_row_odd">
              <div class="td_row_odd">true</div>
            </td>
            <td class="td_row_odd">
              <table style="width:100%">
                <tbody>
                  <tr>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">name</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">type</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">required</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">default</div>
                    </td>
                    <td>
                      <div style="font-weight: bold; font-size: 14px">description</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">id</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">integer</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">yes</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">0</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Unique ID assigned to this MLD.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">ssid</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd"></div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">SSID used by all the links that are a part of this MLD.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">key</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">string</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even"></div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Password used by all links that are a part of this MLD.</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_odd">
                      <div class="td_row_odd">type</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">string</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">no</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">unknown</div>
                    </td>
                    <td class="td_row_odd">
                      <div class="td_row_odd">Human readable type of the interfaces belonging to the MLD (fronthaul/backhaul/combined).</div>
                    </td>
                  </tr>
                  <tr>
                    <td class="td_row_even">
                      <div class="td_row_even">enabled</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">boolean</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">no</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">true</div>
                    </td>
                    <td class="td_row_even">
                      <div class="td_row_even">Whether the MLD is enabled or not.</div>
                    </td>
                  </tr>
                </tbody>
              </table>
            </td>
          </tr>
        </tbody>
      </table>
    </td>
  </tr>
</tbody>