#include <QtCore>
int main(int argc,char** argv){QCoreApplication app(argc,argv);QString root=app.applicationDirPath();auto args=app.arguments();bool probe=false;QString token;for(auto a:args)if(a.startsWith("--pdfboard-update-probe=")){probe=true;token=a.section('=',1);}
if(probe&&QFileInfo::exists(root+"/fail-startup"))return 7;
QFile f(root+(probe?"/.pdfboard-update/health.json":"/old-restarted"));if(f.open(QIODevice::WriteOnly))f.write(probe?QJsonDocument(QJsonObject{{"token",token},{"version","test.9"}}).toJson():QByteArray("yes"));return 0;}
