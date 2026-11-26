//! Optional status-only Android companion. Explicit authorized ADB transport,
//! no network, no remote commands exposed by the companion receiver.
use crate::adb::Adb;
use std::time::{Duration,Instant};

const TIMEOUT:Duration=Duration::from_millis(1500);
const HEARTBEAT:Duration=Duration::from_secs(4);
const PROBE_PERIOD:Duration=Duration::from_secs(30);

#[derive(Debug,Clone)]
pub struct Session {
    pub wifi:bool,
    pub hevc:bool,
    pub width:u32,
    pub height:u32,
    pub fps:u32,
    pub lens:String,
    pub mic:bool,
}
impl Session {
    fn args(&self)->Vec<String>{
        vec!["--es".into(),"link".into(),if self.wifi{"WLAN"}else{"USB"}.into(),
            "--es".into(),"codec".into(),if self.hevc{"H265"}else{"H264"}.into(),
            "--ei".into(),"width".into(),self.width.to_string(),
            "--ei".into(),"height".into(),self.height.to_string(),
            "--ei".into(),"fps".into(),self.fps.to_string(),
            "--es".into(),"lens".into(),safe_lens(&self.lens),
            "--ez".into(),"mic".into(),self.mic.to_string()]
    }
}
fn safe_lens(lens:&str)->String{
    let valid=|v:&str|!v.is_empty()&&v.len()<=4&&v.bytes().all(|b|b.is_ascii_digit());
    let mut parts=lens.split(':');
    if parts.next().is_some_and(valid)&&parts.next().is_none_or(valid)&&parts.next().is_none(){lens.into()}else{"unknown".into()}
}
fn broadcast(adb:&Adb,serial:&str,session:Option<&Session>)->bool{
    let mut args:Vec<String>=["shell","am","broadcast","--user","0","-n",
        r"dev.jstudios.lenslink/.MainActivity\$SessionReceiver",
        "-a","dev.jstudios.lenslink.SESSION","--ez","active",
        if session.is_some(){"true"}else{"false"}].into_iter().map(str::to_string).collect();
    if let Some(s)=session{args.extend(s.args());}
    let refs:Vec<&str>=args.iter().map(String::as_str).collect();
    adb.run_within(Some(serial),&refs,TIMEOUT).is_ok_and(|s|s.contains("result=-1"))
}
#[derive(Default)]
pub struct CompanionLink{
    last:Option<(String,Instant)>,
    probe:Option<(String,Instant,bool)>,
}
impl CompanionLink{
    pub fn sync(&mut self,adb:&Adb,session:Option<(String,Session)>){
        let serial=session.as_ref().map(|(s,_)|s.as_str());
        if self.last.as_ref().is_some_and(|(old,_)|Some(old.as_str())!=serial){
            if let Some((old,_))=self.last.take(){let _=broadcast(adb,&old,None);}
        }
        let Some((serial,session))=session else{return};
        if self.last.as_ref().is_some_and(|(old,at)|old==&serial&&at.elapsed()<HEARTBEAT){return;}
        if self.probe.as_ref().is_none_or(|(old,at,_)|old!=&serial||at.elapsed()>=PROBE_PERIOD){
            let found=adb.run_within(Some(&serial),&["shell","pm","path","--user","0","dev.jstudios.lenslink"],TIMEOUT)
                .is_ok_and(|s|s.contains("package:"));
            self.probe=Some((serial.clone(),Instant::now(),found));
        }
        if self.probe.as_ref().is_some_and(|(_,_,found)|*found){
            let ok=broadcast(adb,&serial,Some(&session));
            if ok && self.last.is_none(){log::info!("Android companion status link active");}
            self.last=Some((serial.clone(),Instant::now()));
            if !ok{self.probe=Some((serial,Instant::now(),false));}
        }
    }
}
#[cfg(test)]
mod tests{
    use super::*;
    #[test]fn lens_is_safe_for_shell(){
        assert_eq!(safe_lens("0:7"),"0:7");
        assert_eq!(safe_lens("2"),"2");
        assert_eq!(safe_lens("0; echo x"),"unknown");
        assert_eq!(safe_lens("0:7:2"),"unknown");
    }
}
