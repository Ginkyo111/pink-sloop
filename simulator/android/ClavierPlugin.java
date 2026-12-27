// SPDX-License-Identifier: GPL-3.0-only
package io.github.ginkyo111.pinksloop;

import android.Manifest;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothManager;
import android.bluetooth.le.BluetoothLeScanner;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanFilter;
import android.bluetooth.le.ScanResult;
import android.bluetooth.le.ScanSettings;
import android.content.Context;
import android.media.midi.MidiDevice;
import android.media.midi.MidiDeviceInfo;
import android.media.midi.MidiManager;
import android.media.midi.MidiOutputPort;
import android.media.midi.MidiReceiver;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.os.ParcelUuid;
import com.getcapacitor.JSArray;
import com.getcapacitor.JSObject;
import com.getcapacitor.PermissionState;
import com.getcapacitor.Plugin;
import com.getcapacitor.PluginCall;
import com.getcapacitor.PluginMethod;
import com.getcapacitor.annotation.CapacitorPlugin;
import com.getcapacitor.annotation.Permission;
import com.getcapacitor.annotation.PermissionCallback;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

/** A Bluetooth MIDI keyboard: looked for, opened, and what it plays told to the page ("midi", {d: [status, a, b]}). */
@CapacitorPlugin(name = "Clavier", permissions = {
    @Permission(alias = "ble", strings = {"android.permission.BLUETOOTH_SCAN", "android.permission.BLUETOOTH_CONNECT"}),
    @Permission(alias = "lieu", strings = {Manifest.permission.ACCESS_FINE_LOCATION})})
public class ClavierPlugin extends Plugin {
    private static final ParcelUuid MIDI = ParcelUuid.fromString("03B80E5A-EDE8-4B33-A751-6CE34EC4C700");
    private final Handler main = new Handler(Looper.getMainLooper());
    private final Set<String> told = new HashSet<>();
    private final List<MidiOutputPort> ports = new ArrayList<>();
    private ScanCallback scan;
    private MidiDevice open;
    private int turn;                                           // the opening asked last: an older one's answer is closed again

    private BluetoothAdapter ble() {
        BluetoothManager m = (BluetoothManager) getContext().getSystemService(Context.BLUETOOTH_SERVICE);
        return m == null ? null : m.getAdapter();
    }
    private static String need() { return Build.VERSION.SDK_INT >= 31 ? "ble" : "lieu"; }
    private MidiManager midi() { return (MidiManager) getContext().getSystemService(Context.MIDI_SERVICE); }

    @Override
    public void load() {
        MidiManager m = midi();
        if (m != null) m.registerDeviceCallback(new MidiManager.DeviceCallback() {
            @Override
            public void onDeviceRemoved(MidiDeviceInfo i) {
                if (open != null && open.getInfo().equals(i)) { drop(); notifyListeners("gone", new JSObject()); }
            }
        }, main);
    }

    /** looks for keyboards for 15 s: "found" {id, name} for each, then "done"; rejects: absent (no Bluetooth), eteint, refuse */
    @PluginMethod
    public void scan(PluginCall call) {
        if (ble() == null || midi() == null) { call.reject("absent"); return; }
        if (getPermissionState(need()) != PermissionState.GRANTED) requestPermissionForAlias(need(), call, "allowed");
        else begin(call);
    }

    @PermissionCallback
    private void allowed(PluginCall call) {
        if (getPermissionState(need()) != PermissionState.GRANTED) call.reject("refuse");
        else if (call.getMethodName().equals("connect")) connect(call);
        else begin(call);
    }

    private void begin(PluginCall call) {
        try {
            BluetoothLeScanner s = ble().isEnabled() ? ble().getBluetoothLeScanner() : null;
            if (s == null) { call.reject("eteint"); return; }
            end();
            told.clear();
            ScanCallback c = scan = new ScanCallback() {
                @Override
                public void onScanResult(int type, ScanResult r) {
                    try {
                        BluetoothDevice d = r.getDevice();
                        String n = r.getScanRecord() != null && r.getScanRecord().getDeviceName() != null ? r.getScanRecord().getDeviceName() : d.getName();
                        if (told.add(d.getAddress())) notifyListeners("found", new JSObject().put("id", d.getAddress()).put("name", n == null ? "" : n));
                    } catch (SecurityException e) { /* taken back meanwhile */ }
                }
                @Override
                public void onScanFailed(int code) { notifyListeners("done", new JSObject()); }
            };
            s.startScan(Collections.singletonList(new ScanFilter.Builder().setServiceUuid(MIDI).build()),
                new ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build(), c);
            main.postDelayed(() -> { if (scan == c) { end(); notifyListeners("done", new JSObject()); } }, 15000);
            call.resolve();
        } catch (Exception e) { call.reject(e instanceof SecurityException ? "refuse" : String.valueOf(e.getMessage())); }
    }

    private void end() {
        ScanCallback c = scan;
        scan = null;
        if (c != null) try { ble().getBluetoothLeScanner().stopScan(c); } catch (Exception e) { /* off already */ }
    }

    /** {id}: opens it -> {name}; rejects: eteint, refuse, echec */
    @PluginMethod
    public void connect(PluginCall call) {
        if (ble() == null || midi() == null) { call.reject("absent"); return; }
        if (getPermissionState(need()) != PermissionState.GRANTED) { requestPermissionForAlias(need(), call, "allowed"); return; }
        main.post(() -> {
            try {
                if (!ble().isEnabled()) { call.reject("eteint"); return; }
                end();
                drop();
                int mine = ++turn;
                boolean[] said = {false};
                BluetoothDevice d = ble().getRemoteDevice(call.getString("id"));
                main.postDelayed(() -> { if (!said[0]) { said[0] = true; if (mine == turn) turn++; call.reject("echec"); } }, 12000);
                midi().openBluetoothDevice(d, m -> {
                    if (m == null || mine != turn) { shut(m); if (!said[0]) { said[0] = true; call.reject("echec"); } return; }
                    said[0] = true;
                    open = m;
                    Flux f = new Flux();
                    for (MidiDeviceInfo.PortInfo p : m.getInfo().getPorts()) if (p.getType() == MidiDeviceInfo.PortInfo.TYPE_OUTPUT) {
                        MidiOutputPort o = m.openOutputPort(p.getPortNumber());
                        if (o == null) continue;
                        ports.add(o);
                        o.connect(new MidiReceiver() {
                            @Override
                            public void onSend(byte[] b, int at, int n, long when) { f.feed(b, at, n, ClavierPlugin.this::tell); }
                        });
                    }
                    if (ports.isEmpty()) { drop(); call.reject("echec"); return; }
                    String n = m.getInfo().getProperties().getString(MidiDeviceInfo.PROPERTY_NAME);
                    call.resolve(new JSObject().put("name", n == null ? "" : n));
                }, main);
            } catch (Exception e) { call.reject(e instanceof SecurityException ? "refuse" : "echec"); }
        });
    }

    private void tell(int st, int a, int b) { JSArray d = new JSArray(); d.put(st); d.put(a); d.put(b); notifyListeners("midi", new JSObject().put("d", d)); }

    private static void shut(java.io.Closeable c) { if (c != null) try { c.close(); } catch (Exception e) { /* gone */ } }
    private void drop() { for (MidiOutputPort p : ports) shut(p); ports.clear(); shut(open); open = null; }

    @PluginMethod
    public void close(PluginCall call) { main.post(() -> { turn++; end(); drop(); call.resolve(); }); }

    @Override
    protected void handleOnDestroy() { end(); drop(); }
}
