//
// skkserv.cc: ＳＫＫサーバとの接続を制御する。
//
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <memory.h>
#include <ctype.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <sys/types.h>

#include <local_types.h>
#include <list.h>
#include <skkserv.h>

#define PORT_NUMBER 1178
#define SERVICENAME "skkserv"

static int check_last_size( char* s );
static void append_candidate( List<char>* out_slot, const char* cand );

//
// SkkServ(): コンストラクタ
//
SkkServ::SkkServ( const char* hn )
{
  sfd = -1;
  rfp = wfp = NULL;

  if( hn == NULL && (hn = getenv( "SKKSERVER" )) == NULL )
    hn = "localhost";
  strncpy( hostname, hn, sizeof(hostname)-1 );
  hostname[ sizeof(hostname)-1 ] = 0;

  // ポート番号は /etc/services の skkserv を優先し、無ければ 1178 を使う。
  char port[16];
  struct servent* serv = getservbyname( SERVICENAME, "tcp" );
  snprintf( port, sizeof(port), "%d",
	   serv != NULL ? ntohs(serv->s_port) : PORT_NUMBER );

  struct addrinfo hints, *res = NULL, *ai;
  memset( &hints, 0, sizeof(hints) );
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  if( getaddrinfo( hostname, port, &hints, &res ) == 0 ){
    for( ai = res ; ai != NULL ; ai = ai->ai_next ){
      if( (sfd = socket( ai->ai_family, ai->ai_socktype, ai->ai_protocol )) < 0 )
	continue;
      if( connect( sfd, ai->ai_addr, ai->ai_addrlen ) == 0 )
	break;
      close( sfd );
      sfd = -1;
    }
    freeaddrinfo( res );
  }
  if( sfd >= 0 ){
    rfp = fdopen( sfd, "r" );
    wfp = fdopen( dup(sfd), "w" );
  }else{
    // サーバが無くても、ローカル辞書だけで動作を続ける。
    // （標準エラー出力は端末の文字コードに依存しないよう英語で出す）
    fprintf( stderr, "xee: cannot connect to SKK server %s:%s; "
	    "kana-kanji conversion uses the local dictionary only.\n",
	    hostname, port );
  }

  char dict_file[1024];
  sprintf( dict_file, "%s/.skk-jisyo", getenv("HOME") );
  FILE* dfp = fopen( dict_file, "r" );
  if( dfp != NULL ){
    char buf[ 1024*10 ];
    while( fgets( buf, sizeof(buf), dfp ) != NULL ){
      if( strncmp( buf, ";;", 2 ) != 0 ){
//	char* foo = new char[ strlen(buf)+1 ];
//	strcpy( foo, buf );
//	local_dict.append( foo );
	local_dict.append( strdup(buf) );
      }
    }
    fclose( dfp );
  }
}
  
//
// ~SkkServ(): デストラクタ
//
SkkServ::~SkkServ()
{
  if( sfd >= 0 ){
    fprintf( wfp, "0\n" );
    fflush( wfp );
  }
}

//
// convert_word(): 与えられた文字列を元に変換処理を行う。
//
void SkkServ::convert_word( char* in, List<char>* out_slot )
{
  // まずローカル辞書から検索する。
  for( int i = 0 ; i < local_dict.count() ; i++ ){
    char word[1024];
    char* w = local_dict.get(i);
    char* sp = strchr( w, '/' );
    memcpy( word, w, sp-w );
    word[ sp-w-1 ] = 0;
    if( strcmp( word, in ) == 0 ){
      char buf[1024];
      strcpy( buf, sp );
      // '/'で囲まれた文字列を分解して、out_slot に追加してゆく。
      for( int p = 1 ; buf[ p ] != 0 && buf[ p ] != '\n' ; ){
	if( buf[p] == 0x5b ) // '[' です (^^ヾ
	  break;
	int m; for( m = p ; buf[ m ] != '/' ; m++ )
	  ;
	buf[ m ] = 0;
	append_candidate( out_slot, &buf[p] );
	p += strlen( &buf[ p ] )+1;
      }
      // 見付けた行をリストの先頭に移動させる。
      // これは、ワード完補機能に利用するため。
      if( i > 0 ){
	char* p = local_dict.get(i);
	local_dict.unlink( LIST_TOP, i, 0 );
	local_dict.insert( LIST_TOP, 0, p );
      }
      break; // return; とすると、ローカル辞書の内容しか反映されない。
    }
  }

  // 次に、サーバと通信を行う。
  if( sfd < 0 )
    return;
  fprintf( wfp, "1%s \n", in );
  fflush( wfp );
  char r;
  read( sfd, &r , 1 );
  if( r == '1' ){ // 変換成功。
    char buf[1024*10];
    fgets( buf, sizeof(buf), rfp );
    // '/'で囲まれた文字列を分解して、out_slot に追加してゆく。
    for( int p = 1 ; buf[ p ] != 0 && buf[ p ] != '\n' ; ){
      int m; for( m = p ; buf[ m ] != '/' ; m++ )
	;
      buf[ m ] = 0;
      append_candidate( out_slot, &buf[p] );
      p += strlen( &buf[ p ] )+1;
    }
  }else while( read( sfd, &r, 1 ) > 0 && r != '\n') // 変換失敗。
    ;
}

//
// append_candidate(): 候補を out_slot に追加する。
// 今の SKK 辞書は「斬;人を斬る」のように ';' の後に注釈を付けるので、
// 注釈を取り除く。EUC-JP の２バイト文字は両バイトとも 0x80 以上なので、
// ';' を探して切っても文字を壊さない。
//
static void append_candidate( List<char>* out_slot, const char* cand )
{
  char* c = strdup( cand );
  char* semi = strchr( c, ';' );
  if( semi != NULL && semi != c )
    *semi = 0;
  out_slot->append( c );
}

//
// 与えられた文字列を完補する文字を出力する。
//
Boolean SkkServ::complesion_word( char* in, char* out )
{
  for( int i = 0 ; i < local_dict.count() ; i++ ){
    char* p = local_dict.get(i);
    if( strncmp( p, in, strlen(in) ) == 0 ){
      char* ep = strchr( p, ' ' );
      memcpy( out, p, ep-p );
      out[ ep-p ] = 0;
      if( check_last_size(out) == 1 )
	out[ ep-p-1 ] = 0;
      return 1;
    }
  }
  return 0;
}

//
// check_last_size(): 文字列を調べて最後の文字のバイト数を返す。
//
static int check_last_size( char* s )
{
  Boolean c = 1;
  for( int i = 0 ; s[i] != 0 ; ){
    if( (unsigned char)s[i] & 0x80 )
      c = 2;
    else
      c = 1;
    i += c;
  }
  return c;
}
