public class Driver {
    public static void main(String[] args) {
        ImmutableIntArray src = ImmutableIntArray.of(1, 2, 3, 4);
        reverseAndSumResult r = epi.reverseAndSum(src);

        ImmutableIntArray dst = r.v0;
        int total = r.v1;

        System.out.print("dst = [");
        for (int i = 0; i < dst.length(); i++) {
            if (i > 0) System.out.print(", ");
            System.out.print(dst.get(i));
        }
        System.out.println("]");
        System.out.println("total = " + total);
    }
}