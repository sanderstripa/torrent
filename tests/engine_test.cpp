#include "engine.h"
#include <libtorrent/create_torrent.hpp>
#include <libtorrent/bencode.hpp>
#include <libtorrent/magnet_uri.hpp>
#include <libtorrent/torrent_info.hpp>
#include <libtorrent/torrent_status.hpp>
#include <libtorrent/settings_pack.hpp>
#include <libtorrent/version.hpp>
static_assert(LIBTORRENT_VERSION_NUM == 20103, "Torrent requires libtorrent 2.1.3");
static_assert(TORRENT_USE_RTC == 0, "WebTorrent must remain disabled");
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <thread>
#include <chrono>
#include <stdexcept>
static void require(bool condition,char const* message) {if(!condition) throw std::runtime_error(message);}
int main() {
 auto root=std::filesystem::temp_directory_path()/("Torrent-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 try {
  std::cout << "Linked libtorrent: " << lt::version() << '\n';
  require(std::string(lt::version()).rfind("2.1.3", 0) == 0, "Unexpected linked libtorrent version");
  std::filesystem::create_directories(root/"seed");
  {std::ofstream f(root/"seed"/"sample.bin",std::ios::binary);std::string bytes(65536,'T');f.write(bytes.data(),bytes.size());}
  lt::file_storage files; files.add_file("sample.bin",65536); lt::create_torrent creator(files,16384,lt::create_torrent::v1_only);lt::set_piece_hashes(creator,utf8((root/"seed").wstring()));
  std::vector<char> bytes;lt::bencode(std::back_inserter(bytes),creator.generate()); auto torrent=root/"sample.torrent"; {std::ofstream f(torrent,std::ios::binary);f.write(bytes.data(),bytes.size());}
  std::string magnet;
  boost::asio::io_context probeContext;boost::asio::ip::tcp::acceptor probe(probeContext,{boost::asio::ip::address_v4::loopback(),0});auto port=probe.local_endpoint().port();probe.close();
  lt::settings_pack seedSettings;seedSettings.set_str(lt::settings_pack::listen_interfaces,"127.0.0.1:"+std::to_string(port));seedSettings.set_bool(lt::settings_pack::enable_dht,false);seedSettings.set_bool(lt::settings_pack::enable_lsd,false);seedSettings.set_bool(lt::settings_pack::enable_upnp,false);seedSettings.set_bool(lt::settings_pack::enable_natpmp,false);
  lt::session seed(seedSettings);lt::add_torrent_params seedParams;seedParams.ti=std::make_shared<lt::torrent_info>(utf8(torrent.wstring()));seedParams.save_path=utf8((root/"seed").wstring());seedParams.flags|=lt::torrent_flags::seed_mode;seedParams.flags&=~(lt::torrent_flags::paused|lt::torrent_flags::auto_managed);auto seedHandle=seed.add_torrent(seedParams);
  auto waitFor=[&](auto predicate,char const* message) {auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(25);while(!predicate()){if(std::chrono::steady_clock::now()>deadline)throw std::runtime_error(message);std::this_thread::sleep_for(std::chrono::milliseconds(100));}};
  waitFor([&]{return seed.listen_port()!=0;},"loopback seed did not listen");
  {
   Engine isolated(root/"vpn-state");
   auto handle=isolated.add(utf8(torrent.wstring()),utf8((root/"vpn-download").wstring()),false);
   boost::asio::ip::tcp::acceptor blockedProbe(probeContext,{boost::asio::ip::address_v4::loopback(),0});auto blockedPort=blockedProbe.local_endpoint().port();blockedProbe.close();
   isolated.enableVpnProxy(blockedPort);
   handle.unset_flags(lt::torrent_flags::auto_managed);handle.resume();handle.connect_peer(lt::tcp::endpoint(lt::address_v4::loopback(),seed.listen_port()));
   std::this_thread::sleep_for(std::chrono::seconds(2));
   require(handle.status().total_wanted_done==0,"VPN failure leaked torrent traffic directly");
   handle.pause();isolated.remove(handle);isolated.disableVpnProxy();isolated.shutdown();
  }
  {
   Engine e(root/"state");auto h=e.add(utf8(torrent.wstring()),utf8((root/"download").wstring()),true);
   require(e.items.size()==1,"torrent was not added");require(bool(h.torrent_file()),"metadata missing");
   std::vector<lt::download_priority_t> priorities{lt::top_priority};h.prioritize_files(priorities);h.unset_flags(lt::torrent_flags::auto_managed);h.pause();e.items[0].selectPending=false;e.items[0].stopped=true;
   h.unset_flags(lt::torrent_flags::default_dont_download);h.resume();h.connect_peer(lt::tcp::endpoint(lt::address_v4::loopback(),seed.listen_port()));waitFor([&]{return h.status().is_seeding;},"loopback .torrent download did not finish");h.pause();
   magnet=lt::make_magnet_uri(h);e.shutdown();require(e.errors.empty(),"resume save failed");
  }
  {
   Engine e(root/"state");require(e.items.size()==1,"state not restored");require(e.items[0].stopped,"stop state lost");auto h=e.items[0].handle;require(h.get_file_priorities()[0]==lt::top_priority,"file priority lost");
   require(bool(h.status().flags&lt::torrent_flags::paused),"pause state lost");h.resume();h.pause();
   e.remove(h);e.shutdown();require(e.items.empty(),"removal failed");
  }
  {
   Engine e(root/"state");require(e.items.empty(),"removed torrent resurrected");auto h=e.add(magnet,utf8((root/"magnet").wstring()),true);require(h.is_valid(),"magnet not added");require(e.items[0].selectPending,"magnet selection flag missing");e.shutdown();
  }
  {Engine e(root/"state");require(e.items.size()==1&&e.items[0].selectPending,"magnet state not restored");e.remove(e.items[0].handle);e.shutdown();}
  {
   Engine e(root/"magnet-state");auto h=e.add(magnet,utf8((root/"magnet-transfer").wstring()),true);h.connect_peer(lt::tcp::endpoint(lt::address_v4::loopback(),seed.listen_port()));waitFor([&]{return bool(h.torrent_file());},"magnet metadata not fetched");require(h.status().total_wanted_done==0,"payload downloaded before file selection");h.prioritize_files({lt::top_priority});h.unset_flags(lt::torrent_flags::default_dont_download);h.resume();waitFor([&]{return h.status().is_seeding;},"magnet transfer did not finish");e.shutdown();
   h.flush_cache();waitFor([&]{std::ifstream file(root/"magnet-transfer"/"sample.bin",std::ios::binary);std::string content((std::istreambuf_iterator<char>(file)),{});return content==std::string(65536,'T');},"downloaded payload differs from seed");
  }
  {
   Engine e(root/"concurrency-state");
   auto destination=utf8((root/"concurrency-download").wstring());
   std::vector<lt::torrent_handle> downloads;
   for(char digit : std::string("123")) {
    downloads.push_back(e.add("magnet:?xt=urn:btih:"+std::string(40,digit),destination,false));
   }

   auto secondSeed=root/"seed"/"second.bin";
   std::filesystem::copy_file(root/"seed"/"sample.bin",secondSeed);
   lt::file_storage secondFiles;
   secondFiles.add_file("second.bin",65536);
   lt::create_torrent secondCreator(secondFiles,16384,lt::create_torrent::v1_only);
   auto seedPath=utf8((root/"seed").wstring());
   lt::set_piece_hashes(secondCreator,seedPath);
   auto secondTorrent=root/"second.torrent";
   std::vector<char> secondBytes;
   lt::bencode(std::back_inserter(secondBytes),secondCreator.generate());
   {
    std::ofstream file(secondTorrent,std::ios::binary);
    file.write(secondBytes.data(),secondBytes.size());
   }
   auto first=e.add(utf8(torrent.wstring()),seedPath,false);
   auto second=e.add(utf8(secondTorrent.wstring()),seedPath,false);
   auto active=[](lt::torrent_status const& status) {
    return bool(status.flags&lt::torrent_flags::auto_managed)&&!(status.flags&lt::torrent_flags::paused);
   };
   waitFor([&] {
    auto firstStatus=first.status();
    auto secondStatus=second.status();
    return firstStatus.is_seeding&&active(firstStatus)&&secondStatus.is_seeding&&active(secondStatus)
     &&std::all_of(downloads.begin(),downloads.end(),[&](auto const& handle) {
      auto status=handle.status();
      return active(status)&&status.state==lt::torrent_status::downloading_metadata;
     });
   },"three downloads and two seeds did not stay active together");
   e.shutdown();
  }
  seed.remove_torrent(seedHandle);std::cout<<"torrent, magnet, loopback transfer, priorities, pause, stop, persistence, removal: PASS\nTest data: "<<root<<'\n';return 0;
 } catch(std::exception const& e) {std::cerr<<e.what()<<"\nTest data: "<<root<<'\n';return 1;}
}
