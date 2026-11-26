//! Raw PCM from scrcpy 4.1 to a dedicated virtual render endpoint.
use std::io::{Read,Write};
use std::net::{TcpStream,Shutdown};
use std::path::PathBuf;
use std::process::{Command,Stdio};
use std::os::windows::process::CommandExt;
use std::sync::{Arc,atomic::{AtomicBool,Ordering}};
use std::thread::JoinHandle;
use std::time::Duration;

fn helper()->Option<PathBuf>{
    let exe=std::env::current_exe().ok()?;
    let installed=exe.parent()?.join("resources").join("lenslink-mic-render.exe");
    installed.is_file().then_some(installed).or_else(|| {
        let local=PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("resources/lenslink-mic-render.exe");
        local.is_file().then_some(local)
    })
}
pub fn available()->bool{
    helper().and_then(|p|Command::new(p).arg("--probe").creation_flags(0x08000000)
        .stdin(Stdio::null()).stdout(Stdio::null()).stderr(Stdio::null()).status().ok())
        .is_some_and(|s|s.success())
}
pub struct AudioWorker {
    socket:TcpStream,
    thread:Option<JoinHandle<()>>,
    pub active:Arc<AtomicBool>,
}
impl AudioWorker{
    pub fn start(socket:&TcpStream)->std::io::Result<Self>{
        let mut reader=socket.try_clone()?;
        let socket=socket.try_clone()?;
        let active=Arc::new(AtomicBool::new(false));
        let flag=active.clone();
        let thread=std::thread::Builder::new().name("lenslink-mic".into()).spawn(move||{
            let result=(||->Result<(),String>{
                reader.set_read_timeout(Some(Duration::from_secs(2))).map_err(|e|e.to_string())?;
                let mut header=[0u8;4];
                reader.read_exact(&mut header).map_err(|e|e.to_string())?;
                if u32::from_be_bytes(header)!=0x00726177{return Err("Android microphone not available (raw codec header missing)".into())}
                let path=helper().ok_or("microphone render helper not found")?;
                let mut child=Command::new(path).creation_flags(0x08000000).stdin(Stdio::piped()).stdout(Stdio::null()).stderr(Stdio::null()).spawn().map_err(|e|e.to_string())?;
                let mut input=child.stdin.take().ok_or("microphone stdin missing")?;
                let mut header=[0u8;12];
                let mut data=[0u8;65536];
                let result=(||->Result<(),String>{
                    loop{
                        reader.read_exact(&mut header).map_err(|e|e.to_string())?;
                        let len=u32::from_be_bytes(header[8..].try_into().unwrap()) as usize;
                        if len==0 || len>data.len() || len%4!=0 {return Err("invalid PCM packet".into())}
                        reader.read_exact(&mut data[..len]).map_err(|e|e.to_string())?;
                        input.write_all(&data[..len]).map_err(|e|e.to_string())?;
                        flag.store(true,Ordering::Release);
                    }
                })();
                flag.store(false,Ordering::Release);
                drop(input);
                // The helper has bounded rendering waits and exits on EOF.
                let _=child.wait();
                result
            })();
            flag.store(false,Ordering::Release);
            let _=reader.shutdown(Shutdown::Both);
            if let Err(e)=result{log::info!("microphone ended: {e}");}
        })?;
        Ok(Self{socket,thread:Some(thread),active})
    }
}
impl Drop for AudioWorker{
    fn drop(&mut self){
        let _=self.socket.shutdown(Shutdown::Both);
        if let Some(t)=self.thread.take(){let _=t.join();}
    }
}
