# make a big submission script

#touch big$1
sed s/minervame5A/minervame5A/ $1 > big$1
sed s/minervame5A/minervame6A/ $1 >> big$1
sed s/minervame5A/minervame6B/ $1 >> big$1
sed s/minervame5A/minervame6C/ $1 >> big$1
sed s/minervame5A/minervame6D/ $1 >> big$1
sed s/minervame5A/minervame6E/ $1 >> big$1
sed s/minervame5A/minervame6F/ $1 >> big$1
sed s/minervame5A/minervame6G/ $1 >> big$1
sed s/minervame5A/minervame6H/ $1 >> big$1
sed s/minervame5A/minervame6I/ $1 >> big$1
sed s/minervame5A/minervame6J/ $1 >> big$1
# echo "done building big file"

# # The following removes the copy command and appends one to the end
# export string="cp \$0 \${OUTDIR}/subscript"
# export filename=big$1
# # echo "${string}"
# # echo $filename
# sed -i '' '/${string}/d' $filename
# echo "\n" >> $filename
# echo $string >> $filename