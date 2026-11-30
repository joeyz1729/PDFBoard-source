# PDFBoard 网站部署记录

## 当前：中文字体试用下载（2026-11-17，北京时间）

用户明确授权上传已完成的中文字体测试包、更新网站下载并推送GitHub。网站 https://pb.joeyz.top/ 主下载已为 **1.0 中文字体试用版**，仍是候选状态。没有重打或修改本次软件ZIP，没有合并master或创建Release。

- 产品源码：`ef8882fa0654c999ea55d4153a47e4b09e4d66d9`；产品测试和限制见 [字体报告](CJK-FALLBACK.md)。老师原始故障PDF尚未取得，不宣称已解决该现场故障。
- COS新前缀：`downloads/candidates/1.0.0/ef8882fa0654/`。上传前无对象；软件ZIP、源码ZIP、SHA256SUMS.txt均经实际HTTPS全量回读，字节数与SHA256一致。既有对象、桶ACL均保留。

| 文件 | 字节数 | SHA256 |
|---|---:|---|
| PDFBoard-1.0-cjk-trial1.zip | 267203469 | 4F508F076A102E6361098822060F9C98FB0FAAE91D62D52EDDBC17D277F269B1 |
| PDFBoard-cjk-source-ef8882f.zip | 87366202 | 22AA1327D049C9EB0E338A65732CB2043886ED9FE437314C2091A424C0823481 |

- 网站由干净提交 `5473ab212f4957dc0da59bc624ce3de2c0a48ca0` 生成；Git分支 `codex/cjk-font-fallback` 已推送，后续记录提交不改变线上静态文件或产品。
- 新静态目录 `/www/wwwroot/pdfboard/releases/03712d0adeaa9c55`，归档SHA256 `03712d0adeaa9c55a265edc2cbb6eeaa4ac9c02f0b2dcfbc39f23d308a2ec02e`；原目录 `/www/wwwroot/pdfboard/releases/04e15a069ef6e861` 保留。
- 2026-11-17 11:01（北京时间）完成线上核验：18个静态文件全量回读一致；首页浏览器确认候选状态、新包大小、日期及新下载链接。未修改CSS和布局，本轮未重跑手机截图或产品回归。
- 3项下载状态测试、8项离线发布规则测试通过；5页54个本地引用、18文件与本次独立教师材料ZIP一致。软件ZIP没有独立guide.html，本次没有向原包回填教程，也不声称该包内教程与网页逐字校验通过。
- 主站、题库和PDFBoard站点均200，HTTP转HTTPS正常；三个Nginx配置哈希与上线前相同。没有调整DNS、证书、服务配置或权限。原下载的状态、长度、ETag不变。
- preview.14两份清单仍为1012829字节，SHA256 `C8BE07630472AB5626DF429ABDC456DDDFF5E108146E0016C040F58C9AD911ED`；未向旧版推送升级。
- 回退：仅通过临时软链接原子切换 `/www/wwwroot/pdfboard/current` 回 `/www/wwwroot/pdfboard/releases/04e15a069ef6e861`，然后回读页面。保留新旧COS文件，不触碰更新清单或其他站点。此处为操作记录，不表示已经回退。
- 本机证据：`build-baseline/website-cjk-20261117/` 中的 `inventory.json`、`cos-before.json`、`old-downloads-before.json`、`uploads.json`、`site-transfer.json`、`live-checks.json` 与 `materials/static-checks.json`；不加入Git。许可进一步核查和真实一体机/USB/下载安全提示边界继续保留。

## 历史：解压路径修订 r2（2026-11-07，北京时间）

用户要求处理老师遇到的“路径太长”解压错误；完成独立修订包、测试、Git备份和网站候选下载替换。程序功能不变，产品身份74c3349，打包身份f79cd7a；详见 [本次交付与旧系统证据](PORTABLE-SHORTPATHS-R2.md)。

- 新包 `PDFBoard-1.0-trial-r2.zip`：252309321字节，SHA256 `3F2B7C5E24C90D99B8E5991636B547C039652639F7C1A5C5E2769675CA1F2838`。
- COS全新前缀 `downloads/candidates/1.0.0/f79cd7afb593/`：新程序ZIP、原产品对应源码ZIP、打包补充源码ZIP和SHA256SUMS.txt，全部公开HTTPS全量回读一致。旧对象保留，ACL未改。
- 网站生成提交 `bf2d85eac818e261ccec9a3008ea1d40ce6dd887`，干净状态；Git分支 `codex/portable-short-paths` 已推送，未合并master或创建Release。
- 2026-11-07 20:36（北京时间）完成线上回读。新静态目录 `/www/wwwroot/pdfboard/releases/04e15a069ef6e861`，归档SHA256 `04e15a069ef6e8613c1dff7a5758c964a9da08df12d5b29443a03162a8c1c4f4`。18个静态文件回读哈希匹配；5页、54个本地引用、离线材料一致性检查通过。浏览器已核对新下载地址、包大小和候选状态。本轮未改CSS或页面布局，未重跑手机截图。
- 主站、题库与PDFBoard均200，HTTP跳转HTTPS正常；三个Nginx配置与前次哈希一致。原下载状态/长度/ETag不变。
- preview.14两份更新清单均保持1012829字节、SHA256 `C8BE07630472AB5626DF429ABDC456DDDFF5E108146E0016C040F58C9AD911ED`；未推送旧版升级。
- 回退：仅将 `/www/wwwroot/pdfboard/current` 通过临时软链接原子回指旧目录 `/www/wwwroot/pdfboard/releases/fb6907369cbc2c30`，然后回读页面。不要删除新旧COS对象，不动其他站点配置或更新通道。
- 原工作区证据：`build-baseline/portable-shortpaths-r2/delivery.json`、`uploads.json`、`live-checks.json`、`site-transfer.json`；其中包含解压逐文件校验、运行退出和保留项记录。许可来源未完成部分、真实USB及学校验收边界继续保留。

## 历史：兼容试用下载更新（2026-11-07，北京时间）

用户批准推送兼容分支、上传独立候选下载并更新网站。网站 https://pb.joeyz.top/ 的主下载现为 **1.0 兼容试用版**；不创建正式 Release，不切换自动更新源。

- 产品原包：`74c334943266729362d4d69dbe7fad34c15fabbe`，未重打、未修改；目标为 Win10 1607 起及 Win11 x64，1607/1703虚拟机已验证，其他系统与现场验收边界见 [兼容交付报告](COMPAT-DELIVERY-74c3349.md)。
- 网站生成提交：`46ffc6309a268ffecbf5752a77218547b346eb3b`，干净状态生成；后续部署记录提交不改变网站文件或产品。
- GitHub：推送 `codex/win10-1607-compat`，包含产品、测试、构建与网站记录；不合并 master、不创建标签/Release、不修改仓库私有状态。公开源码通过 COS 提供。
- COS 新前缀：`downloads/candidates/1.0.0/74c334943266/`，原有对象和桶ACL不变。真实链接统一维护在 `site/release.json`。

| 文件 | 字节数 | SHA256 |
|---|---:|---|
| PDFBoard-v1.0.0-win10-1607-compat-trial-74c3349.zip | 252556139 | 3AAA49A186AFA662AFDCE7EEB985FD2DEFB81E797C2317A309E5A13F33153FC6 |
| PDFBoard-win10-1607-compat-74c3349-source.zip | 72694360 | CDCE95DBC09B53531DEFF977D6C73199B92853B676C522BD3A85D0B34C7B6EFF |

两包及同目录 `SHA256SUMS.txt` 均经公开 HTTPS 全量回读，大小与哈希一致。Qt补充源码链接保留；许可来源未完成部分继续如实注明。软件包内原有离线说明保持原样，本次网站材料另生成，不回填旧包。

### 部署与验证

- 服务器新静态目录 `/www/wwwroot/pdfboard/releases/fb6907369cbc2c30`；`current` 已原子切换到该目录。旧目录 `/www/wwwroot/pdfboard/releases/12ab289219587def` 保留。
- 静态归档 SHA256：`fb6907369cbc2c30a440da072359969dbc6ddc0ffdc61bfbe106d3f713fc5d5f`。18个文件在切换前验证、切换后经HTTPS逐一回读匹配。
- 生成检查：5页、54个内部引用、18文件与独立离线材料ZIP一致；下载状态3项测试通过，离线发布规则检查通过。本轮不重新宣称产品回归。
- 浏览器复核1280像素桌面与390像素手机下载区，中文、按钮和新链接可见，无横向溢出。
- 主站、题库、PDFBoard站点均200，HTTP跳转HTTPS正常；三个Nginx配置哈希与上线前相同。没有改DNS、证书、服务配置或权限。
- 原候选产品、源码、Qt材料与校验文件的公开状态、大小及ETag与上线前一致。
- `updates/channels/stable.json` 与 `updates/versions/0.1.0-preview.14.json` 上线前后均为1012829字节，SHA256仍为 `C8BE07630472AB5626DF429ABDC456DDDFF5E108146E0016C040F58C9AD911ED`。
- `.git/config`、配置源、模板、目录索引仍不可公开读取。
- 证据：原项目 `build-baseline/website-compat-20261107/` 下的 `deployment.json`、`uploads.json`、`live-checks.json`、`site-transfer.json`、静态检查及桌面/手机截图。一次本地部署记录读取采用GBK而失败；服务器切换已成功，修正UTF-8后只做回读核验，没有重复部署。

### 本次回退

如需撤回新下载展示，将 `/www/wwwroot/pdfboard/current` 通过临时软链接原子回指 `/www/wwwroot/pdfboard/releases/12ab289219587def`，再回读网站确认。不要重写主站/题库配置、DNS、证书或14更新清单。新旧COS对象均保留供追溯；网站回退不要求删除兼容试用包。此处记录操作方法，不代表已执行回退。

## 首次上线历史（2026-10-23）

2026-10-23（北京时间）：用户明确批准网站上线和候选包独立 COS 下载。网站为 https://pb.joeyz.top/ ，软件状态仍为 **1.0 试用版**，不是正式版发布或更新通道切换。

## 软件与下载

- 产品源码：`4367da9157a5174ee08b15829dc64923d87f245a`。既有候选包原样上传，没有重打或修改程序。
- COS：`pdfboard-updates-1342954620`，`ap-chongqing`。沿用已有公共读取权限，没有修改桶 ACL。
- 下载前缀：`downloads/candidates/1.0.0/4367da9157a5/`，含程序 ZIP、对应源码 ZIP 和 `SHA256SUMS.txt`。
- Qt 补充资料：`sources/qt/20261023/BA80946DC676533E/PDFBoard-qt-source-evidence-20261023.zip`。
- 真实 URL 集中在 `site/release.json`，来源页提供源码与 Qt 补充资料入口。来源核查由用户决定暂缓，不宣称完整许可核查通过，不联系上游。

| 文件 | 字节数 | SHA256 |
|---|---:|---|
| PDFBoard-v1.0.0-windows-x64-license-candidate.zip | 246972126 | AD81FF29F92CB20556A22DA8B572D02CA5930F41593BE4409A9F8517E6E32D84 |
| PDFBoard-v1.0.0-license-candidate-source.zip | 73951800 | F3FFEC1F22B37469A47A4E1D06364E7B5D0F8848EDE948148ACDD4BAEF836179 |
| PDFBoard-qt-source-evidence-20261023.zip | 759334149 | BA80946DC676533EAF1BD9C76B4D993545C8AB6BD72381F6EE1A811CA3D4BE10 |

三个 ZIP 均完成公开 HTTPS 全量回读，大小与哈希一致。所有上传对象都在新增前缀，未覆盖旧对象。

## 托管与证书

- 腾讯云首尔 Lighthouse：`lhins-a4022tgw`，IP `43.155.201.189`。
- 阿里云新增 DNS：`pb` A 记录，TTL 600，记录 ID `2113532715928054784`；其他解析保持不变。
- 独立 Nginx 配置：`/www/server/panel/vhost/nginx/pb.joeyz.top.conf`。
- 网站根目录：`/www/wwwroot/pdfboard/current`，指向 `releases/12ab289219587def`。只包含生成后的18个静态文件。
- 部署 tar SHA256 为 `12ab289219587def2e6f48f99b5ebc998f524f18cd6bd57e4896e3f022ea3e0e`，逐文件清单记录在本机证据 `site-transfer.json`；生成源码是本分支的网站改动，以 Git 提交和静态文件哈希共同追溯。
- Let's Encrypt 证书：`/etc/letsencrypt/live/pb.joeyz.top/`，首次有效期至 2027-01-21。使用 webroot `/www/wwwroot/pdfboard/acme`，复用已启用的 `certbot-renew.timer` 和现有 Nginx 检查/重载 hook。自动续期配置已核对，未来真实续期未发生。
- HTTP 跳转 HTTPS，禁用站点目录索引；没有新增账号、后台、访问统计脚本。服务器保留常规访问/错误日志。

主站和题库部署前后均 HTTP 200，原配置 SHA256 保持不变：

- `joeyz.top.conf`：`1dc8daffa648eb7b445d2ed3f4fb44403198872a602ca76df9e2f5558e16515a`
- `aporia.joeyz.top.conf`：`830d1a911aa4f2439f0672d75f565081f8af009f2b7cb3bd84860a0243099438`

## 检查与证据

本机证据根目录：`build-baseline/website-deploy-20261023/`（不入 Git）。

- `uploads.json`：公开下载完整回读结果；`dns-before.json` / `dns-after.json`：解析前后核对。
- `live-checks.json`：18个在线文件逐一匹配、3个网站正常、HTTP跳转、`.git/config` / 配置源 / 模板 / 目录索引不可公开读取。
- `cos-before.json`：旧更新通道基线。部署后 `updates/channels/stable.json` 和 `updates/versions/0.1.0-preview.14.json` 均保持 SHA256 `C8BE07630472AB5626DF429ABDC456DDDFF5E108146E0016C040F58C9AD911ED`。
- 网页生成检查：5页、54个内部引用、18文件与离线 ZIP 一致；3项下载状态测试通过；8项离线发布规则测试通过（首次受沙箱临时目录权限阻挡，正常权限重跑通过）。
- 浏览器复核桌面和390像素窄屏，页面无横向溢出，保留真实截图证据；教程跳转正常。
- 未重复软件课堂回归：没有修改产品代码或软件包。学校触摸、长期授课、U盘及实际下载后的 Windows 安全检查仍待现场反馈。
- 未推送 Git、未创建 Release、未修改自动更新源；14、pre15、r2 和其他旧候选保留。

## 维护与回退

网站维护只修改 `site/` 和材料生成器；生成到新目录、运行静态检查，再传到新的 release 目录，核对逐文件哈希后切换 `current`。只允许静态文件，不把仓库根目录作为站点根目录。COS 已上传路径保持不可变。

首次部署前的主站、题库配置及 PDFBoard HTTP 准备配置保存在 `/www/backup/pdfboard-launch-20261023/`。回退网站时，将本次新增的 `pb.joeyz.top.conf` 移到该备份目录，运行 Nginx 配置检查后平滑重载；如需撤回 DNS，仅删除上述新建记录 ID。不要恢复覆盖主站或题库配置，不修改旧更新源。COS 候选与源码保留供追溯，不自动删除；后续网站更新优先回指上一个 release 目录。

外链核查发现 GitHub 仓库为 private，匿名访问仓库及14 Release页面均404，已通过GitHub插件确认权限状态。网站不再向老师提供这两个不可公开访问的链接；对应源码改由已验证的COS包提供，不变更仓库可见性、不触碰旧Release。
