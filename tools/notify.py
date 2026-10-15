"""Send one expiring notification to Desk Pet."""
import argparse
import uuid
from mqtt_bus import Publisher

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--type',choices=['info','done','alert'],default='info')
    p.add_argument('--title',required=True)
    p.add_argument('--message',default='')
    p.add_argument('--ttl',type=int,default=300)
    args=p.parse_args()
    if not args.title or len(args.title)>64 or len(args.message)>256 or not 1<=args.ttl<=86400:
        p.error('title: 1..64 chars, message: <=256 chars, ttl: 1..86400 seconds')
    pub=Publisher()
    try: pub.send('event',dict(id=uuid.uuid4().hex,type=args.type,title=args.title,message=args.message,ttl_seconds=args.ttl))
    finally: pub.close()

if __name__=='__main__': main()
