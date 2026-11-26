package dev.jstudios.lenslink;

import android.Manifest;
import android.app.Activity;
import android.content.*;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.hardware.camera2.*;
import android.hardware.camera2.params.StreamConfigurationMap;
import android.os.*;
import android.provider.Settings;
import android.util.Range;
import android.util.Size;
import android.view.*;
import android.widget.*;
import java.util.*;

public final class MainActivity extends Activity {
    private static final int ACCENT=0xffb9c5ff, PANEL=0xff15151b, MUTED=0xffa4a4b0;
    private LinearLayout root, body, nav;
    private ScrollView scroll;
    private String page="home", report="";
    private boolean de;
    private boolean keepAwake;
    private boolean dimScreen;
    private boolean dimDuringStream;
    private TextView sessionView;
    private static final String SESSION_PREFS="lenslink_session";
    private static final String SESSION_ACTION="dev.jstudios.lenslink.SESSION";
    // Status-only receiver: no camera control, execution, network or background capture.
    public static final class SessionReceiver extends BroadcastReceiver {
        @Override public void onReceive(Context context,Intent intent) {
            if(!SESSION_ACTION.equals(intent.getAction()))return;
            boolean live=intent.getBooleanExtra("active",false);
            String link=intent.getStringExtra("link"),codec=intent.getStringExtra("codec"),lens=intent.getStringExtra("lens");
            if(!"USB".equals(link)&&!"WLAN".equals(link))link="";
            if(!"H264".equals(codec)&&!"H265".equals(codec))codec="";
            if(lens==null||!lens.matches("[0-9]{1,4}(:[0-9]{1,4})?"))lens="";
            int w=Math.max(0,Math.min(4096,intent.getIntExtra("width",0)));
            int h=Math.max(0,Math.min(4096,intent.getIntExtra("height",0)));
            int fps=Math.max(0,Math.min(240,intent.getIntExtra("fps",0)));
            context.getSharedPreferences(SESSION_PREFS,MODE_PRIVATE).edit()
                .putBoolean("active",live).putLong("updated",SystemClock.elapsedRealtime())
                .putString("link",link).putString("codec",codec).putString("lens",lens)
                .putInt("width",w).putInt("height",h).putInt("fps",fps)
                .putBoolean("mic",live&&intent.getBooleanExtra("mic",false)).apply();
            setResultCode(Activity.RESULT_OK);
        }
    }
    private boolean sessionLive(){
        SharedPreferences p=getSharedPreferences(SESSION_PREFS,MODE_PRIVATE);
        long age=SystemClock.elapsedRealtime()-p.getLong("updated",-1);
        return p.getBoolean("active",false)&&age>=0&&age<15000;
    }
    private void updateSession(){
        if(sessionView==null||!page.equals("home"))return;
        if(!sessionLive()){
            sessionView.setText(tr("Windows: keine aktive LensLink-Sitzung","Windows: no active LensLink session"));
            sessionView.setTextColor(MUTED);return;
        }
        SharedPreferences p=getSharedPreferences(SESSION_PREFS,MODE_PRIVATE);
        sessionView.setText(tr("LensLink überträgt","LensLink streaming")+" · "+p.getString("link","")
            +"\n"+p.getInt("width",0)+" × "+p.getInt("height",0)+" · "+p.getInt("fps",0)+" FPS · "+p.getString("codec","")
            +"\n"+tr("Objektiv: ","Lens: ")+p.getString("lens","")+" · "+tr("Mikrofon: ","Microphone: ")+(p.getBoolean("mic",false)?tr("An","On"):tr("Aus","Off")));
        sessionView.setTextColor(ACCENT);
    }
    private TextView thermalView;
    private TextView cameraView;
    private CameraManager cameraManager;
    private final Set<String> unavailableCameras=new TreeSet<>();
    private final CameraManager.AvailabilityCallback cameraAvailability=new CameraManager.AvailabilityCallback(){
        @Override public void onCameraAvailable(String id){unavailableCameras.remove(id);updateCameraStatus();}
        @Override public void onCameraUnavailable(String id){unavailableCameras.add(id);updateCameraStatus();}
    };
    private final Handler timer=new Handler(Looper.getMainLooper());
    private final Runnable tick=new Runnable(){public void run(){if(page.equals("home")){updateBattery();updateThermal();updateCameraStatus();updateSession();}applyDisplay();timer.postDelayed(this,2000);}};
    private TextView battery;
    private String tr(String german,String english){return de?german:english;}
    private int dp(float v){return Math.round(v*getResources().getDisplayMetrics().density);}
    private GradientDrawable bg(int color,int radius){GradientDrawable b=new GradientDrawable();b.setColor(color);b.setCornerRadius(dp(radius));return b;}
    private TextView text(String s,int size,int color){TextView v=new TextView(this);v.setText(s);v.setTextColor(color);v.setTextSize(size);return v;}
    private LinearLayout stack(){LinearLayout l=new LinearLayout(this);l.setOrientation(LinearLayout.VERTICAL);return l;}
    private void pad(View v,int p){v.setPadding(dp(p),dp(p),dp(p),dp(p));}
    private void gap(LinearLayout l,int n){View v=new View(this);l.addView(v,new LinearLayout.LayoutParams(1,dp(n)));}
    private void bold(TextView v){v.setTypeface(Typeface.DEFAULT,Typeface.BOLD);}
    private void card(String title,String detail){
        LinearLayout c=stack();c.setBackground(bg(PANEL,22));pad(c,16);
        TextView t=text(title,17,Color.WHITE);bold(t);c.addView(t);
        gap(c,6);TextView d=text(detail,14,MUTED);d.setTextIsSelectable(true);c.addView(d);
        body.addView(c,new LinearLayout.LayoutParams(-1,-2));gap(body,12);
    }
    private void action(String label,Runnable f){
        Button b=new Button(this);b.setText(label);b.setAllCaps(false);b.setTextColor(ACCENT);b.setBackground(bg(PANEL,22));b.setMinHeight(dp(52));b.setOnClickListener(v->f.run());
        body.addView(b,new LinearLayout.LayoutParams(-1,dp(54)));gap(body,10);
    }
    @Override public void onCreate(Bundle state){
        super.onCreate(state);de=Locale.getDefault().getLanguage().equals("de");
        keepAwake=getPreferences(0).getBoolean("awake",false);
        dimScreen=getPreferences(0).getBoolean("dim",false);
        dimDuringStream=getPreferences(0).getBoolean("dim_stream",false);
        cameraManager=(CameraManager)getSystemService(CAMERA_SERVICE);
        applyDisplay();
        try{cameraManager.registerAvailabilityCallback(cameraAvailability,timer);}catch(Exception ignored){}
        if(keepAwake)getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        show("home");timer.post(tick);
    }
    @Override protected void onDestroy(){timer.removeCallbacksAndMessages(null);if(cameraManager!=null)cameraManager.unregisterAvailabilityCallback(cameraAvailability);super.onDestroy();}
    private void show(String name){
        page=name;root=stack();root.setBackgroundColor(Color.BLACK);
        root.setOnApplyWindowInsetsListener((v,i)->{v.setPadding(i.getSystemWindowInsetLeft(),i.getSystemWindowInsetTop(),i.getSystemWindowInsetRight(),i.getSystemWindowInsetBottom());return i;});
        LinearLayout head=stack();pad(head,20);TextView h=text("LensLink",29,Color.WHITE);bold(h);head.addView(h);head.addView(text("by JStudios  ·  0.1.0",12,ACCENT));root.addView(head);
        scroll=new ScrollView(this);scroll.setFillViewport(true);body=stack();pad(body,16);scroll.addView(body);root.addView(scroll,new LinearLayout.LayoutParams(-1,0,1));
        nav=new LinearLayout(this);nav.setOrientation(LinearLayout.HORIZONTAL);nav.setGravity(Gravity.CENTER);nav.setBackground(bg(0xff202026,28));pad(nav,5);
        String[] pages={"home","cameras","settings"};String[] labels={tr("Start","Home"),tr("Kameras","Cameras"),tr("Einstellungen","Settings")};
        for(int k=0;k<pages.length;k++){final String dest=pages[k];Button b=new Button(this);b.setText(labels[k]);b.setAllCaps(false);b.setTextSize(12);b.setTextColor(page.equals(dest)?ACCENT:MUTED);b.setBackground(bg(page.equals(dest)?0xff33334a:0xff202026,24));b.setOnClickListener(v->show(dest));nav.addView(b,new LinearLayout.LayoutParams(0,dp(46),1));}
        LinearLayout.LayoutParams np=new LinearLayout.LayoutParams(-1,-2);np.setMargins(dp(16),dp(8),dp(16),dp(12));root.addView(nav,np);setContentView(root);root.requestApplyInsets();
        if(name.equals("home"))home();else if(name.equals("cameras"))cameras();else settings();
    }
    private void home(){
        card(tr("Companion · lokal","Companion · local"),tr("Die Windows-App steuert den Videostream per autorisiertem USB- oder kabellosem Debugging. Diese Companion-App zeigt Gerätezustand, Kamera-Verfügbarkeit und Display-Einstellungen. Die Übertragung steuerst du in LensLink für Windows.","The Windows app controls video via authorized USB or wireless debugging. This companion app shows device status, camera availability and display settings. Start and stop the stream in LensLink for Windows."));
        sessionView=text("",16,ACCENT);pad(sessionView,16);sessionView.setBackground(bg(PANEL,22));body.addView(sessionView);updateSession();gap(body,12);
        battery=text("",18,ACCENT);pad(battery,16);battery.setBackground(bg(PANEL,22));body.addView(battery);updateBattery();gap(body,12);
        thermalView=text("",16,ACCENT);pad(thermalView,16);thermalView.setBackground(bg(PANEL,22));body.addView(thermalView);gap(body,12);
        cameraView=text("",16,ACCENT);pad(cameraView,16);cameraView.setBackground(bg(PANEL,22));body.addView(cameraView);gap(body,12);
        updateThermal();updateCameraStatus();
        card(tr("Gerät","Device"),Build.MANUFACTURER+" "+Build.MODEL+"\nAndroid "+Build.VERSION.RELEASE+" · API "+Build.VERSION.SDK_INT);
        action(tr("Entwickleroptionen öffnen","Open developer options"),()->{try{startActivity(new Intent(Settings.ACTION_APPLICATION_DEVELOPMENT_SETTINGS));}catch(Exception e){startActivity(new Intent(Settings.ACTION_SETTINGS));}});
        action(tr("Kamerafähigkeiten prüfen","Inspect camera capabilities"),()->show("cameras"));
        action(tr("WLAN-Kopplung vorbereiten","Prepare wireless pairing"),()->{
            new android.app.AlertDialog.Builder(this).setTitle(tr("Sicheres WLAN-Debugging","Secure wireless debugging"))
                .setMessage(tr("Entwickleroptionen → Drahtloses Debugging → Gerät mit Kopplungscode oder QR-Code koppeln. Den Code in LensLink für Windows eingeben. Keine unverschlüsselte ADB-TCP-Verbindung verwenden.",
                  "Developer options → Wireless debugging → Pair with code or QR. Enter the code in LensLink for Windows. Do not use unencrypted ADB TCP."))
                .setPositiveButton(tr("Entwickleroptionen","Developer options"),(d,w)->{try{startActivity(new Intent(Settings.ACTION_APPLICATION_DEVELOPMENT_SETTINGS));}catch(Exception e){startActivity(new Intent(Settings.ACTION_SETTINGS));}}).setNegativeButton(tr("Schließen","Close"),null).show();
        });
    }
    private void applyDisplay(){
        WindowManager.LayoutParams lp=getWindow().getAttributes();
        lp.screenBrightness=(dimScreen||(dimDuringStream&&sessionLive()))?0.02f:WindowManager.LayoutParams.BRIGHTNESS_OVERRIDE_NONE;
        getWindow().setAttributes(lp);
    }
    private void updateThermal(){
        if(thermalView==null||!page.equals("home"))return;
        PowerManager pm=(PowerManager)getSystemService(POWER_SERVICE);
        int level=pm.getCurrentThermalStatus();
        String[] names=de?new String[]{"Normal","Leicht","Moderat","Stark","Kritisch","Notfall","Abschaltung"}:new String[]{"Normal","Light","Moderate","Severe","Critical","Emergency","Shutdown"};
        thermalView.setText(tr("System-Thermalstatus: ","System thermal status: ")+(level>=0&&level<names.length?names[level]:level));
        thermalView.setTextColor(level>=PowerManager.THERMAL_STATUS_SEVERE?0xffffa26b:ACCENT);
    }
    private void updateCameraStatus(){
        if(cameraView==null||!page.equals("home"))return;
        cameraView.setText(unavailableCameras.isEmpty()?tr("Kamera-IDs verfügbar","Camera IDs available"):
            tr("Belegt / nicht verfügbar: ","Busy / unavailable: ")+unavailableCameras.toString()+tr("\nDies ist Androids Verfügbarkeitssignal, keine eindeutige LensLink-Erkennung.","\nThis is Android availability, not proof LensLink is streaming."));
    }
    private void updateBattery(){if(battery==null)return;Intent b=registerReceiver(null,new IntentFilter(Intent.ACTION_BATTERY_CHANGED));if(b==null)return;int t=b.getIntExtra(BatteryManager.EXTRA_TEMPERATURE,Integer.MIN_VALUE),level=b.getIntExtra(BatteryManager.EXTRA_LEVEL,-1),scale=b.getIntExtra(BatteryManager.EXTRA_SCALE,100);int status=b.getIntExtra(BatteryManager.EXTRA_STATUS,-1);battery.setText(tr("Akku","Battery")+"  "+(level>=0&&scale>0?Math.round(100f*level/scale)+"%":"—")+"   ·   "+(t==Integer.MIN_VALUE?"—":String.format(Locale.getDefault(),"%.1f °C",t/10f))+"\n"+(status==BatteryManager.BATTERY_STATUS_CHARGING?tr("Lädt","Charging"):tr("Nicht im Ladevorgang","Not charging")));}
    private void cameras(){
        if(checkSelfPermission(Manifest.permission.CAMERA)!=PackageManager.PERMISSION_GRANTED){
            card(tr("Kamerazugriff erforderlich","Camera permission required"),tr("Für vollständige Camera2-Metadaten wird die Berechtigung benötigt. Es werden keine Bilder aufgenommen.","Full Camera2 metadata requires permission. No images are captured."));
            action(tr("Berechtigung anfragen","Request permission"),()->requestPermissions(new String[]{Manifest.permission.CAMERA},7));return;
        }
        StringBuilder all=new StringBuilder("LensLink capability report\n"+Build.MODEL+" Android "+Build.VERSION.RELEASE+"\n");
        try{
            CameraManager m=(CameraManager)getSystemService(CAMERA_SERVICE);
            for(String id:m.getCameraIdList()){
                CameraCharacteristics c=m.getCameraCharacteristics(id);
                Integer f=c.get(CameraCharacteristics.LENS_FACING);
                String facing=f==null?"?":f==CameraCharacteristics.LENS_FACING_BACK?tr("Rückseite","Back"):f==CameraCharacteristics.LENS_FACING_FRONT?tr("Front","Front"):tr("Extern","External");
                StringBuilder info=new StringBuilder("ID: "+id+" · "+facing+"\n");
                info.append("ISO: ").append(c.get(CameraCharacteristics.SENSOR_INFO_SENSITIVITY_RANGE)).append("\n");
                info.append(tr("Belichtung (ns): ","Exposure (ns): ")).append(c.get(CameraCharacteristics.SENSOR_INFO_EXPOSURE_TIME_RANGE)).append("\n");
                info.append("AF: ").append(Arrays.toString(c.get(CameraCharacteristics.CONTROL_AF_AVAILABLE_MODES))).append("\n");
                info.append("AWB: ").append(Arrays.toString(c.get(CameraCharacteristics.CONTROL_AWB_AVAILABLE_MODES))).append("\n");
                info.append("AE FPS: ").append(Arrays.toString(c.get(CameraCharacteristics.CONTROL_AE_AVAILABLE_TARGET_FPS_RANGES))).append("\n");
                info.append(tr("Physische IDs: ","Physical IDs: ")).append(c.getPhysicalCameraIds()).append("\n");
                if(Build.VERSION.SDK_INT>=30)info.append("Zoom: ").append(c.get(CameraCharacteristics.CONTROL_ZOOM_RATIO_RANGE)).append("\n");
                StreamConfigurationMap sm=c.get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP);
                if(sm!=null){Size[] sizes=sm.getOutputSizes(android.media.MediaCodec.class);if(sizes!=null){for(Size s:sizes){if(s.getWidth()>=1280&&s.getHeight()>=720){long ns=sm.getOutputMinFrameDuration(android.media.MediaCodec.class,s);info.append(s.getWidth()).append(" × ").append(s.getHeight()).append(" · ").append(ns>0?String.format(Locale.ROOT,"%.1f fps max",1e9/ns):"fps ?").append("\n");}}}}
                String val=info.toString();all.append(val).append("\n");card(tr("Kamera ","Camera ")+id,val);
            }
            if(m.getCameraIdList().length==0)card(tr("Keine Kamera gemeldet","No cameras reported"),"Camera2");
        }catch(Exception e){card(tr("Abfragefehler","Query failed"),e.toString());}
        report=all.toString();
        action(tr("Diagnose kopieren","Copy diagnostics"),()->{((ClipboardManager)getSystemService(CLIPBOARD_SERVICE)).setPrimaryClip(ClipData.newPlainText("LensLink",report));Toast.makeText(this,tr("Kopiert","Copied"),Toast.LENGTH_SHORT).show();});
    }
    @Override public void onRequestPermissionsResult(int req,String[] p,int[] grants){super.onRequestPermissionsResult(req,p,grants);if(req==7)show("cameras");}
    private void settings(){
        card(tr("Datenschutz","Privacy"),tr("Kein Netzwerkzugriff, kein Konto, keine Telemetrie. Kameradaten werden ausschließlich lokal gelesen.","No network access, no account, no telemetry. Camera data is read locally only."));
        action(tr("Display wach halten: ","Keep screen awake: ")+(keepAwake?tr("An","On"):tr("Aus","Off")),()->{keepAwake=!keepAwake;getPreferences(0).edit().putBoolean("awake",keepAwake).apply();if(keepAwake)getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);else getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);show("settings");});
        action(tr("Display abdunkeln: ","Dim display: ")+(dimScreen?tr("An","On"):tr("Aus","Off")),()->{
            dimScreen=!dimScreen;getPreferences(0).edit().putBoolean("dim",dimScreen).apply();applyDisplay();show("settings");
        });
        action(tr("Bei Stream abdunkeln: ","Dim during stream: ")+(dimDuringStream?tr("An","On"):tr("Aus","Off")),()->{
            dimDuringStream=!dimDuringStream;getPreferences(0).edit().putBoolean("dim_stream",dimDuringStream).apply();applyDisplay();show("settings");
        });
        card(tr("Display-Energie","Display power"),tr("Die Helligkeit wird nur für dieses App-Fenster geändert. Andere Apps und Systemeinstellungen bleiben unverändert.","Brightness is changed only for this app window. Other apps and system settings are unchanged."));
        card("LensLink","Made with ❤️ by Julian Schmitz from JStudios\nv0.1.0 · "+tr("Lokaler Companion","Local companion"));
    }
}
