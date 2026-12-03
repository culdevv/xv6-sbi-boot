CPUS	Số lần	Boot + đủ hart	Log sạch (nghiêm)	Dòng nhiễu/log	Lỗi khác	Hart khởi động (số lần)
1	20	20/20		0/20			7 (tổng 140)	không		h0: 20
2	20	20/20		0/20			6 (tổng 120)	không		h0: 20
3	20	20/20		0/20			5 (tổng 100)	không		h0: 11, h1: 5, h2: 4
4	20	20/20		0/20			4 (tổng 80)	không		h0: 9, h2: 7, h3: 4
8	20	20/20		20/20			0		không		h0: 3, h1: 2, h2: 1, h3: 2, h4: 3, h5: 3, h6: 4, h7: 2


- Hart khởi động không cố định (hart do OpenSBI chọn, không phải kernel). Ở CPUS=8 cả 8 hart từng là hart khởi động và đều boot tốt, nên cơ chế nhận quyền khởi động bằng cờ nguyên tử đúng với mọi hart. Phân bố không đều, hart 0 hay thắng nhất. Ở CPUS=4 chưa thấy hart 1 nào trong 20 lần, đây là quan sát chứ không phải lỗi. Nếu muốn bằng chứng mạnh hơn thì chạy T24 (50 lần ở CPUS=8).
- Kết luận tạm: 100/100 lần boot thành công; 80/100 log có dòng nhiễu get_status error -3 do hỏi hart ngoài -smp; chưa ghi nhận lỗi chạy đua.
