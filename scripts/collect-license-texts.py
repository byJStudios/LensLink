"""Collect license/notice texts from locally resolved Rust and JS dependencies."""
from pathlib import Path
import os,json,re,tomllib,zipfile
root=Path(__file__).resolve().parents[1]
cargo=Path(os.environ.get("CARGO_HOME",str(Path.home()/".cargo")))
out=root/"src-tauri/resources/licenses/third-party-license-texts.zip"
entries={}; index=[]
pat=re.compile(r"^(licen[cs]e|copying|notice|unlicense|copyright|authors)([-_.].*)?$",re.I)
def add(kind,name,version,p,license_text="",source=""):
    prefix=f"{kind}/{name.replace('@','').replace('/','_')}-{version}"
    files=[f for f in p.iterdir() if f.is_file() and pat.match(f.name) and f.stat().st_size<=2_000_000]
    for f in files:
        entries[prefix+"/"+f.name]=f.read_bytes()
    index.append((kind,name,version,len(files),str(license_text or ""),str(source or "")))
for pkg in tomllib.loads((root/"src-tauri/Cargo.lock").read_text(encoding="utf-8"))["package"]:
    if not pkg.get("source","").startswith("registry+"):continue
    for cache in sorted((cargo/"registry/src").glob("*")):
        d=cache/f"{pkg['name']}-{pkg['version']}"
        if d.is_dir():
            meta=tomllib.loads((d/"Cargo.toml").read_text(encoding="utf-8"))["package"]
            add("rust",pkg["name"],pkg["version"],d,meta.get("license",meta.get("license-file","")),meta.get("repository",f"https://crates.io/crates/{pkg['name']}/{pkg['version']}"))
            break
    else:index.append(("rust-not-in-local-cache",pkg["name"],pkg["version"],0,"see original package",f"https://crates.io/crates/{pkg['name']}/{pkg['version']}"))
pnpm=root/"node_modules/.pnpm"
seen=set()
for node in pnpm.glob("*/node_modules"):
    for mf in list(node.glob("*/package.json"))+list(node.glob("@*/*/package.json")):
        if mf.parent.is_symlink():continue
        try: j=json.loads(mf.read_text(encoding="utf-8"));name=j["name"];ver=j["version"]
        except (ValueError,KeyError,OSError):continue
        if (name,ver) in seen:continue
        seen.add((name,ver));repo=j.get("repository",f"https://www.npmjs.com/package/{name}/v/{ver}")
        if isinstance(repo,dict):repo=repo.get("url","")
        add("javascript",name,ver,mf.parent,j.get("license",""),repo)
entries["INDEX.tsv"]=("ecosystem\tname\tversion\tlicense_files\tdeclared_license\tsource\n"+"\n".join("\t".join(map(str,x)) for x in sorted(index))+"\n").encode()
entries["README.txt"]=b"Local dependency-distribution license and notice texts. The lockfiles identify exact source packages; the upstream source registries contain the complete sources. Not all lockfile packages are built on Windows; missing standalone text entries are listed in INDEX.tsv. See THIRD_PARTY_NOTICES.md and original package metadata.\n"
out.parent.mkdir(parents=True,exist_ok=True)
with zipfile.ZipFile(out,"w",compression=zipfile.ZIP_DEFLATED) as z:
    for name,data in sorted(entries.items()):
        z.writestr(zipfile.ZipInfo(name,(1980,1,1,0,0,0)),data,compress_type=zipfile.ZIP_DEFLATED)
print(f"Collected {len(entries)-2} license/notice files from {sum(x[3]>0 for x in index)} packages; index includes {len(index)} packages.")
