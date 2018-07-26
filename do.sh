lflag=false
file=""
oflag=false
fflag=false
iflag=false

while [ $# -gt 0 ]
do
	case "$1" in
		-l) lflag=true;;
		-o) oflag=true;;
		-f) fflag=true;;
		-i) iflag=true;;
		-*) ;;
		*) 	file="$1"
	esac
	shift
done

if [ "$file" == "" ] || [ "$iflag" == true ] || [ "$fflag" == true ] ; then
	
	if [ "$lflag" == true ] ; then
		echo "Compiling from stdin with layout"

		./zds -l > a.ll || exit 1
	else
		echo "Compiling from stdin with blocks"

		./zds > a.ll || exit 1
	fi

	if [ "$oflag" == true ] ; then
		opt -O3 a.ll -S -o a.ll
	fi

	if [ "$iflag" == true ] ; then
		cat a.ll
		exit 0
	fi

	if [ "$oflag" == true ] ; then
		llc -O3 a.ll -o a.s
	else
		llc a.ll -o a.s
	fi

	if [ "$fflag" == true ] ; then
		cat a.s
		exit 0
	fi

	gcc a.s lib.a -no-pie -o a.out
	exit 0
fi

parentPath=$(dirname "$file")
fileName=$(basename "$file" | cut -d. -f1)

exportInt="$parentPath"/a.ll
exportRealInt="$parentPath"/"$fileName".imm

exportOpt="$parentPath"/a.s	
exportRealOpt="$parentPath"/"$fileName".asm

exportFinal="$parentPath"/a.out

if [ "$lflag" == true ] ; then
	echo "Compiling $file with layout"

	./zds -l < $file > $exportInt || exit 1
else
	echo "Compiling $file with blocks"

	./zds < $file > $exportInt || exit 1
fi

if [ "$oflag" == true ] ; then	
	opt -O3 $exportInt -S -o $exportInt
	llc -O3 $exportInt -o $exportOpt
else
	llc $exportInt -o $exportOpt
fi

gcc $exportOpt lib.a -no-pie -o $exportFinal

mv $exportInt $exportRealInt
mv $exportOpt $exportRealOpt

exit 0